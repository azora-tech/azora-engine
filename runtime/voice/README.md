# Embedded English speech

The voice library is built from source, cached in `runtime/build/libazora_voice.a` and linked through the audio package's native library declaration. Run `bash runtime/build.sh` from the engine checkout to rebuild the runtime. Building from a workspace also checks for changes to the archive and adapter before linking. No network connection, system voice, external executable or speech service is required at run time.

## Sources and license

[CMU Flite 2.2](https://github.com/festvox/flite/tree/v2.2) provides the English lexicon, pronunciation rules and three ClusterGen voice models. The source subset in `flite-2.2.tar.gz` retains upstream files unchanged, including copyright notices, COPYING and ACKNOWLEDGEMENTS. See [the upstream license](FLITE-LICENSE.txt). Include this notice with distributed binaries.

| SpeechVoice | Voice model | English variety |
| --- | --- | --- |
| AmericanFemale | cmu_us_slt | US |
| AmericanMale | cmu_us_rms | US |
| ScottishMale | cmu_us_awb | Scottish |

To reproduce the subset, extract [the v2.2 source archive](https://codeload.github.com/festvox/flite/tar.gz/refs/tags/v2.2) (SHA-256 `ab1555fe5adc3f99f1d4a1a0eb1596d329fd6d74f1464a0097c81f53c0cf9e5c`) and run the following in its root using Bash. The gzip timestamp can differ.

```bash
COPYFILE_DISABLE=1 tar -czf flite-2.2.tar.gz COPYING ACKNOWLEDGEMENTS include/*.h \
    src/audio/{audio,au_none,au_streaming,auclient}.c src/audio/native_audio.h \
    src/{cg,hrg,lexicon,regex,speech,stats,synth,wavesynth}/*.c \
    src/{cg,regex,speech}/*.h src/utils/*.c \
    lang/{cmulex,usenglish,cmu_us_slt,cmu_us_rms,cmu_us_awb}/*.{c,h}
```

## Boundary

The Azora adapter in `voice.c` serializes access to Flite's shared voice registry and publishes the synthesized PCM and segment times through a reference-counted handle. A worker retains the handle while generating a line. Stopping a line releases the consumer reference, so replacing a pending line is safe. Flite's audio backend is disabled. Resampling and mixing live in `engine.audio.voice`, with scene controls and actor selection in `engine.lifeforge.speech`. Studio edits those components and shares the same mixing code.
