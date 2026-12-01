# Changes

## 2026-12-01

Reached M144/5 and verified the troll chase startup. Fixed reuse of a pending audio channel and advanced standalone scene fades on presentation frames. Added a post-mirror input replay, an ordered chase trace check and a Russian continuation guide. [Troll chase evidence](docs/verification/m144-troll-start/run.json)

Reached M142/8 after the mirror book, verified both new save states in separate processes, and expanded the door and ledge replay checks. [Mirror evidence](docs/verification/m142-mirror-return/run.json)

Confirmed two routes through M142 door 89 and independent inventory/door-state reloads. Added trace checks, registered-handler scalar writes and door startup-lock detection. [Campaign evidence](docs/verification/m142-cloak85-door89/run.json)

Updated the r713 engine to the M142 campaign baseline. Added the European ASL tools, campaign index, mirror traces, input route and original-code checks. [Current evidence](STATUS.md)

## 2026-11-29

Source-only r713 recovery kit replaces the r607-only entry instructions. Adds current native C++ engine,portable build/extraction/checks,explicit validation limits,original-source evidence summaries,tool links,and an isolated unfinished camera candidate. Removes saves,raw dumps and personal assistant memory from the recovery tree. Existing source licensing is unchanged.
