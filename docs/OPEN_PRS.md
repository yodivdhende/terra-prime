# Open Pull Requests

Snapshot taken 2026-12-28. "Linked issue" is GitHub's closing-issue link on the PR.

| PR | Title | Head branch | Target | Linked issue |
|---|---|---|---|---|
| [#220](https://github.com/yodivdhende/terra-prime/pull/220) | Claude/GitHub issue 122 implant charges | `claude/github-issue-122-kliovv` | `claude/github-issue-161-0cfbtw` | #122 |
| [#219](https://github.com/yodivdhende/terra-prime/pull/219) | TP-0161: battery, power save, and WiFi strength on the handheld | `claude/github-issue-161-0cfbtw` | `claude/github-issue-155-gnx4jw` | #161 |
| [#210](https://github.com/yodivdhende/terra-prime/pull/210) | TP-0142: add missions (schema, repo, API, manage pages) | `claude/missions` | `staging` | #142 |
| [#175](https://github.com/yodivdhende/terra-prime/pull/175) | Rename Party to Subco and add company/backstory support | `claude/github-issue-169-uxhxtz` | `staging` | #169 |
| [#115](https://github.com/yodivdhende/terra-prime/pull/115) | docs: add MQTT migration design document | `claude/cyd-server-communication-19i3aj` | `staging` | None |
| [#103](https://github.com/yodivdhende/terra-prime/pull/103) | Add backlog tasks for mobile-friendly codex (phone home-screen UI) | `claude/mobile-friendly` | `staging` | None |
| [#102](https://github.com/yodivdhende/terra-prime/pull/102) | Add Apps Script project to bridge Sheets with the Railway MySQL DB | `claude/appscript-spreadsheet` | `staging` | None |
| [#79](https://github.com/yodivdhende/terra-prime/pull/79) | API Docs | `claude/api-endpoints-docs-ptd9dw` | `staging` | None |
| [#68](https://github.com/yodivdhende/terra-prime/pull/68) | TP-0035: Implement Schrodinger's cat game mechanic | `claude/shrodingers-cat` | `staging` | #35 |

## Summaries

- **#220** — Implant charges. Large (145 files, +16k/−5k) and has no description.
- **#219** — Handheld firmware: new `power` module reads an INA219 for battery level, light-sleeps after 2 minutes idle, and maps RSSI to 0–4 WiFi bars shown in the status bar and the WS `status` message. Uncompiled and untested on hardware.
- **#210** — Missions: migration `0020_missions.sql`, `mission.repo.ts`, `api/missions` endpoints and manage pages. A mission's print count is derived from its attached printers.
- **#175** — Renames Party to Subco and adds company affiliation, shared backstory and email invites (7-day tokens, auto-join on register). Enforces a single company per subco.
- **#115** — Docs only: plan to replace the WebSocket relay with EMQX/MQTT in six phases.
- **#103** — Backlog task files only (TP-0017 and subtasks .01–.05) for a phone home-screen UI of `/codex`.
- **#102** — Apps Script sidebar to load a table into a sheet and push edits back (UPDATE/INSERT in a transaction).
- **#79** — API endpoint documentation.
- **#68** — Props and NPCs with secretly resolved outcomes revealed on first observation.

## Notes

- **Stacked PRs:** #220 targets #219's head branch, and #219 targets `claude/github-issue-155-gnx4jw`, which has no open PR. Neither targets `staging`, which breaks the branch policy in `CLAUDE.md`.
- **Title/branch mismatch:** #220 is "issue 122" but its base branch is named `issue-161`. #219 is titled TP-0161 but its base branch is `issue-155`.
- **No linked issue:** #115, #103, #102 and #79.
- **Possibly stale:** #68, #79 and #102 have low numbers.
