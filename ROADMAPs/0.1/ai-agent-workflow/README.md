# 14 · AI Driven Agent Workflow

[Azora Engine + Studio 0.1](../../VERSION_0_1_ROADMAP.md) · May 2027 · [Release criteria](../../VERSION_0_1_ROADMAP.md#release-qualification)

**Beta** · [Scene commands and ECS foundation](../../../packages/azora-ecs/src/ecs.az) · Native Studio `native/src/assistant.az` and `native/tests/assistant-fixture.py`

**Baseline.** The native ChatGPT panel uses Codex CLI, selection context, structured proposals and separate application of validated actions. The release target extends this into a common project-aware workflow with three independently qualified providers.

**Related work** · [Full ECS with Relations](../ecs-relations/README.md) · [Strata Materials](../strata-materials/README.md) · [Reactive UI Builder](../reactive-ui-builder/README.md)

**Studio starting point** — `azora-studio/native/src/assistant.az` in the sibling workspace.

## Implementation audit · 14 December 2026

**Engine — Partial** · **Studio — Partial** · [Test record and scope](../AUDIT.md)

Engine supplies transforms, entity operations and vehicle and life constructors. Provider UI and proposal handling are correctly located in Studio. The common validated change-reporting API remains incomplete.

Studio `assistant.az` has one ChatGPT/Codex route with selection snapshots, proposal validation, cancellation and explicit application. No Gemini or Claude adapter was found. The local fixture does not establish authentication, remote responses or provider parity.

**Main gap** — Three-provider interface and reviewable file changes.

**Checklist key** — Checked items are implemented at the scope stated. **Partial** marks existing work with remaining requirements. An unmarked empty box means missing implementation or outstanding verification.

### Verified capabilities

- [x] Reject an invalid proposal, apply the valid local fixture, undo, redo and save exactly one sphere and a six-wheel car. Studio `native/tests/forge.sh` passed using `assistant-fixture.py`.
- [x] Run native project editing, persistence, inspect/build/play and semantic diagnostic checks with the Studio services suite.

## Engine and Studio boundary

- [ ] **Partial** — **Engine owns** provider-independent scene operations, validation, reflection and change reporting.
- [ ] **Partial** — **Studio owns** all provider adapters, credentials, sessions, context consent, diff review and application orchestration.
- [ ] **Partial** — Keep all Studio logic out of Engine. Keep reusable Engine behavior out of Studio. Test scene operations headlessly and provider behavior exclusively in Studio.

## Code and unit tests

- [ ] **Partial** — Follow the [engineering requirements](../engineering/README.md). Split implementation into focused files. Suggested Engine units include `scene_delta.az`, `property_check.az`, `entity_lookup.az`. Keep Studio tools in separate files by interaction.
- [ ] **Partial** — Document public APIs, units, invariants, ownership and failure modes in code. Use appropriate Azora types, contracts, language features and ECS systems for each responsibility.
- [ ] **Partial** — Unit-test every behavior and state transition, including normal, boundary, invalid and recovery paths. Cover invalid scene references and stale revisions in Engine, plus malformed proposals, cancellation and consent changes in Studio. Add a regression test for every fix.

## Provider and session contract

- [ ] **Partial** — Define a native provider interface for account setup, available models, capability discovery, request streaming, structured output, cancellation, usage reporting and recoverable errors. Keep provider metadata configurable. Each adapter declares supported authentication and transport independently.
- [ ] **Partial** — **ChatGPT.** Preserve the current Codex route, detect missing or incompatible CLI versions and map structured proposals into the common action format. Show the selected account route and model.
- [ ] **Gemini.** Add a dedicated integration with account setup, model selection, streaming and a structured response adapter. Normalize partial output, provider refusal, quota and invalid schema errors.
- [ ] **Claude.** Add a dedicated integration with account setup, model selection, streamed content and typed tool proposals. Distinguish an explanation from an actionable edit and handle interrupted responses.
- [ ] Keep provider-specific credentials in the host credential store. Exclude credentials from project files, undo, exports, crash logs and recorded fixtures. Start new provider sessions with an explicit context selection. Require consent before sharing a previous conversation with a different provider.

## From question to verified change

- [ ] **Partial** — **Select context.** Let the user attach the active selection, related components, asset metadata, open code ranges, compiler diagnostics or profiler samples. Show included paths, byte counts and omissions before transmission. Treat project content as data. Respect excluded folders and redact sensitive fields.
- [ ] **Partial** — **Plan.** Distinguish questions, edit proposals and build requests. Resolve stable IDs and capture document revisions. Reject unknown operations, paths outside the project, stale targets, invalid units and unbounded action counts. Provider output has no direct shell or scene-write authority.
- [ ] **Partial** — **Preview.** Show file diffs, before/after component values, additions and removals, estimated affected cells and temporary scene overlays. Group dependent changes and explain why one operation requires another. Allow rejection, revision or selection of independent groups.
- [ ] **Partial** — **Apply.** Run approved changes through normal Studio commands with validation, one undo group and rollback on failure. Revalidate revisions after user edits or provider latency. Require explicit permission for external actions and destructive operations.
- [ ] **Partial** — **Verify.** Run requested compiler checks, asset validation, targeted tests or preview capture. Present actual tool results separately from model summaries. Preserve a redacted audit of provider, actions, changed files, revisions, checks and undo outcome.

## Beta acceptance

- [ ] **Partial** — For each provider, test explanation of a selected component, creation of a reversible scene edit, a targeted `.az` fix with a build check and a rejected proposal. Use deterministic local fixtures in CI plus a separately authorized live smoke test for each adapter before release.
- [ ] **Partial** — Exercise stale selection, malformed output, injection-like text in asset names, denied context, timeouts, rate limits, offline mode, cancellation mid-stream and closing Studio during a request. Require zero unauthorized writes and no automatic rerouting to a different provider.
- [ ] **Partial** — Verify that undo restores file contents, scene references and dirty state. Log time to first response, validation time, change count and reported usage where available. Document setup, data shared, limitations and disconnect steps per provider.
- [ ] Confirm that opening, editing, playing, saving and packaging all work with no account, disabled AI and no network connection. Keep provider tooling out of exported games.

## Release evidence

- [ ] Link the sample project, automated checks, exact build and tested profiles. Attach the measurements or captures required above.
- [ ] Verify save, close, reopen, undo and packaged playback where applicable. Document migration, limitations, fallback behavior and unresolved issues.
