# BytwX-Desktop

The desktop shell of the BytwX Desktop Environment.

## Responsibility

- Shell process `bytwx-shell` (Qt6/QML): panel, launcher, overview, notification
  center, quick settings, desktop/workspace management.
- Window and session integration.
- Composition of BytwX-Design-System components and Platform-Core clients.

## Does NOT contain

- Standalone applications (see BytwX-Applications), service implementations
  (see BytwX-Platform-Core), design tokens (see BytwX-Design-System), packaging.

## Dependencies (downward only)

- `BytwX-Design-System` — pinned tagged releases.
- `BytwX-Platform-Core` — via generated D-Bus client bindings from
  `interfaces/*.xml`.

## Technology

Qt 6 / QML for UI composition, C++ for Qt/native integration. Build: CMake +
Ninja. CI: GitHub Actions (`ci.yml`) — see root `ARCHITECTURE.md` §5.

## Conventions

See root `ARCHITECTURE.md` §4. QML never calls D-Bus or shells out directly; all
platform access goes through typed C++/Rust-backed QObject wrappers.
