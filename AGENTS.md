# Defold repository guidance

## Area guidance

Before working in an area or editing its shared build scripts, read the relevant guidance:

- [Engine guidance](engine/AGENTS.md) for engine source, builds, and tests.
- [Editor guidance](editor/AGENTS.md) for editor development.
- [Bob guidance](com.dynamo.cr/com.dynamo.cr.bob/AGENTS.md) for Bob development and `bob.jar` builds.

## Vita fork

This repository is a hobby fork adding a community PlayStation Vita target
(`armv7-vita`). It is not an official Defold platform and is not intended for
upstreaming.

Before starting Vita work, read [the Vita documentation](docs/vita/README.md),
[the roadmap](docs/vita/ROADMAP.md), and the relevant parts of
[the knowledge base](docs/vita/KNOWLEDGE.md).

- Keep the port a **2D-focused, low-level shim**. Do not add complex Vita-specific
  behavior for unsupported features; reject them at build time instead.
- Keep Vita-specific code localized. Prefer `platform_vita.cmake`,
  `sdk_vita.cmake`, `engine/platform/src/platform_window_vita.cpp`,
  `engine/dlib/src/dlib/sys_vita.cpp`, and similar files over shared-code
  `#ifdef` branches.
- Record durable findings and pitfalls in `docs/vita/KNOWLEDGE.md`; record
  architecture or scope choices in `docs/vita/DECISIONS.md`.
- Update `docs/vita/ROADMAP.md` status and next actions after every meaningful
  change. Do not leave completed work or new blockers undocumented.
- Treat `docs/vita/SCRATCH.md` as ephemeral. Promote useful notes and prune the
  rest.
- Keep documentation compact and current. It is an agent knowledge base, not a
  changelog; link to code or upstream documentation instead of copying it.

## Git hygiene

- Run `git status --short --branch` before and after a work session.
- Keep each commit focused on one problem. Do not mix unrelated changes.
- Commit code and its matching documentation together.
- Do not commit build output, generated files, Vita packages, or local SDKs. Extend
  `.gitignore` when a new artifact class appears.
- Use clear commit prefixes such as `vita:`, `build(vita):`, `bob(vita):`, and
  `docs(vita):`.
- Leave the working tree clean when finished. If work must remain uncommitted,
  state why and what remains.

## License headers

Check `ext_to_license` in [license_data.py](license_data.py) for the file types that should receive a Defold License header. Add the full header only to new first-party files of those types. When editing a first-party file of a listed type with no header or an abbreviated Defold header, add the full header. The `excluded_paths` list limits automatic changes by `apply_license.py`; new first-party files of listed types still need a header there. Preserve third-party notices. Place the header before code (after a shebang, if present), use the file's comment syntax, and update the Defold Foundation end year to the current year. The complete text, without comment markers, is:

```txt
Copyright 2020-2026 The Defold Foundation
Copyright 2014-2020 King
Copyright 2009-2014 Ragnar Svensson, Christian Murray
Licensed under the Defold License version 1.0 (the "License"); you may not use
this file except in compliance with the License.

You may obtain a copy of the License, together with FAQs at
https://www.defold.com/license

Unless required by applicable law or agreed to in writing, software distributed
under the License is distributed on an "AS IS" BASIS, WITHOUT WARRANTIES OR
CONDITIONS OF ANY KIND, either express or implied. See the License for the
specific language governing permissions and limitations under the License.
```

## Changes

- Keep each PR focused on one problem; target `defold:dev` unless instructed otherwise. Link related issues, describe the behavior change, report validation and tested platforms, and include screenshots for editor UI changes.

## Tests

- Prefer explicit events or completion signals over sleeps and other timing-dependent test logic, since timing assumptions can make tests unstable on CI.
