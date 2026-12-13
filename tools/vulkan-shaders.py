"""Cook a Vulkan copy of each entry. The compiler's portable .spv stays intact.

Azora numbers buffers, textures, explicit samplers and inline samplers
independently (sets 0..3), and each shader stage owns its own slots. Pack
those four spaces into one dense set per stage. Two different uniforms at
vertex 1 and fragment 1 must not alias each other.
"""
import os
import re
import struct
import sys
from pathlib import Path


def decode(words):
    return struct.pack(f"<{len(words)}I", *words).split(b"\0")[0].decode()


def cook(path, samplers):
    binary = path.read_bytes()
    words = list(struct.unpack(f"<{len(binary)//4}I", binary))
    if words[0] != 0x07230203 or words[1] != 0x10000:
        raise ValueError(f"{path}: expected portable SPIR-V 1.0")
    sets, bindings, names, pointers, images, variables = {}, {}, {}, {}, {}, {}
    storage_blocks = set()
    at = 5
    while at < len(words):
        count, op = divmod(words[at], 65536)
        if not count or at + count > len(words):
            raise ValueError(f"{path}: truncated instruction")
        args = words[at+1:at+count]
        if op == 15:  # OpEntryPoint
            stage = {0: 1, 4: 16, 5: 32}[args[0]]
            entry = decode(args[2:])
        elif op == 5:  # OpName
            names[args[0]] = decode(args[1:])
        elif op == 71 and args[1] == 3:  # OpDecorate BufferBlock (SPIR-V 1.0)
            storage_blocks.add(args[0])
        elif op == 71 and args[1] in (33, 34):  # OpDecorate Binding / DescriptorSet
            (bindings if args[1] == 33 else sets)[args[0]] = at + 3
        elif op == 25:  # OpTypeImage, Sampled operand
            images[args[0]] = args[6]
        elif op == 32:  # OpTypePointer
            pointers[args[0]] = args[2]
        elif op == 59:  # OpVariable
            variables[args[1]] = (args[0], args[2])
        at += count
    records = bytearray()
    for dense, (identifier, address) in enumerate(bindings.items()):
        namespace, slot = words[sets[identifier]], words[address]
        pointer, storage = variables[identifier]
        flags = 0
        if namespace == 0:
            kind = 7 if pointers[pointer] in storage_blocks else {2: 6, 12: 7}[storage]
        elif namespace == 1:
            kind = {1: 2, 2: 3}[images[pointers[pointer]]]  # sampled or storage image
        elif namespace == 2:
            kind = 0
        elif namespace == 3:
            kind = 0
            name = re.sub(r"^az_s_\d+_", "", names[identifier])
            flags = samplers[name] | 16
        else:
            raise ValueError(f"{path}: unknown descriptor namespace")
        if slot >= 32 or dense >= 64:
            raise ValueError(f"{path}: too many bindings")
        records.extend(bytes((kind, slot, flags, 0)))
        words[sets[identifier]] = int(stage == 16)
        words[address] = dense
    target = path.with_suffix(".vk")
    if len(entry.encode()) >= 128:
        raise ValueError(f"{path}: entry name too long")
    data = struct.pack("<4sII128s", b"AZV1", stage, len(bindings), entry.encode())
    data += records + struct.pack(f"<{len(words)}I", *words)
    if not target.exists() or target.read_bytes() != data:
        target.write_bytes(data)


def sources(root):
    for directory, folders, files in os.walk(root):
        folders[:] = sorted(f for f in folders if not f.startswith(".") and f != "build")
        for file in sorted(files):
            if file.endswith(".az"):
                yield Path(directory, file)


def main(folder, roots):
    samplers = {}
    pattern = r"inline\s+fin\s+(\w+)\s*=\s*(CompareSampler|Sampler)\s*\(([^)]*)\)"
    for root in roots:
        for path in sources(root):
            text = path.read_text(encoding="utf-8")
            if not re.search(r'@Execution\s*\(\s*"GPU"\s*\)', text):
                continue
            for name, kind, args in re.findall(pattern, text):
                parts = [arg.strip() for arg in args.split(",")]
                flags = int(parts[0] == ".Nearest") | (int(parts[1] == ".Repeat") << 1)
                flags |= (int(parts[2:3] == [".Linear"]) << 2) | (int(kind == "CompareSampler") << 3)
                if samplers.setdefault(name, flags) != flags:
                    raise ValueError(f"{path}: ambiguous inline sampler {name}")
    for manifest in folder.rglob("*.spv.stamp"):
        for product in manifest.read_text().splitlines():
            cook(manifest.parent / product, samplers)


if __name__ == "__main__":
    main(Path(sys.argv[1]), list(map(Path, sys.argv[2:])))
