<!-- GENERATED COPY — do not edit.
     Canonical: ~/TON/hq/schematic-rules.md
     Update there, then re-run scripts/sync-project-memos.sh. -->

# TON by Swiss — Engineering Rules (canonical)

**Every agent is bound by this file.** Part A is Ali's rules. Part B is the
firm's engineering rules. Part C is how a new rule gets added. Nothing here is
optional and nothing here is a matter of taste.

```
python3 scripts/kicad/check_ali_rules.py <sheet>.kicad_sch [...]     # house rules
~/TON/scripts/kicad-cli sch erc --exit-code-violations <root>.kicad_sch   # ERC
```

**Run both before asking any human or any agent for a review.** A schematic with
ERRORs does not go to Greta and does not go to Ali. This is not a review round —
it is a 0.2-second script, and it costs nothing.

| Severity | Meaning |
|---|---|
| `ERROR` | BLOCKER. Fix before the sheet leaves the designer's hands. |
| `WARN` | Punch-list item. Carried to the next revision; does not block. |

| Tag | Meaning |
|---|---|
| *checked* | `check_ali_rules.py` enforces it. Never spend a model on it. |
| *CLI* | KiCad's own tooling enforces it. Also free. |
| *human* | Needs judgement. **This is what a review round is for.** |

---

# Part A — Ali's rules (1–15, 28–36)

*Ali's own rules, as he wrote them. These are never renumbered and never
rewritten without him.*

## 1. Small symbols for all passives — *checked*

Resistors, capacitors (polarized or not), coils, diodes and LEDs use the
**small** symbol variant: `R_Small`, `C_Small`, `CP_Small`, `L_Small`,
`D_Small`, `LED_Small`. Never the full-size `Device:R` / `Device:C`.

## 2. Package must match the electrical job — *partly checked*

The agent picks package size and shape from the part's real power and voltage
needs (datasheet, or the vendor's recommendation) — not from habit. The **value
field must state the rating the package was chosen for**:

- Resistors: `6K8/0.25W`
- Capacitors: `100u-16V`

*Checked:* a footprint is assigned, and the value carries a W or V rating.
*Human:* whether that rating is the electrically correct one.

## 3. Resistor footprints live in `PCM_Resistor_SMD_AKL` — *checked*

Example: `PCM_Resistor_SMD_AKL:R_0805_2012Metric_Pad1.20x1.40mm_HandSolder`.
**Not** `Resistor_SMD`.

**Exception (Ali, 2026-12-18):** a power resistor rated **above 1 W** may use a
through-hole footprint from `Resistor_THT` (e.g. the ECU_TESTER 3 W axial dummy
loads, mounted on standoffs for cooling). Its Value must state the rating
(`680R 1% 3W`); the checker allows `Resistor_THT` only when it reads a rating > 1 W.

## 4. Capacitor footprints live in `Capacitor_SMD` — *checked*

Example: `Capacitor_SMD:C_0805_2012Metric_Pad1.18x1.45mm_HandSolder`.
Different library from resistors, always.

## 5. Every part carries an `LCSC` row — *checked*

An `LCSC` row in **Symbol Properties** holding the real part code, e.g.
`C98220`. Store the bare code, not a URL.

## 6. No LCSC part → the row stays empty, and a Taobao link is added — *checked (row) / human (link)*

The row must **exist**. Empty is a valid answer; missing is not. Empty says
"checked, not available"; missing says nothing at all.

**Ali, 2026-11-18:** if the part is not on LCSC, try **Taobao**. Add a `Taobao` row
in Symbol Properties that holds the **full listing URL**, and the link must also show
in the BOM (a "Source/Link" column). LCSC first, always. Taobao only when LCSC has
no part or no usable stock. An empty `LCSC` row with no `Taobao` link is an
unfinished BOM line.

**One shop (Ali, 2026-12-30):** when buying components on Taobao, buy from **as few
shops as possible**, one shop if it can be done. Find a shop that has most of the
list, then search inside that shop for the rest. Use another shop only when the
first one does not have the right part or version, and write the reason beside
that line in the parts list. The correct part always comes before the same shop.
This covers every Taobao purchase, prototype parts included.

## 7. The schematic must be readable by a human — ***human***

The rule that matters most, and the only one no script can decide. Ali must be
able to open the sheet and follow the circuit without getting lost. Signal flows
left to right, power top to bottom; functional blocks grouped and boxed; related
parts together. **Ali's own finished designs are the reference** — not an
AI-generated arrangement that is technically correct and unreadable.

**This is what Greta's review round is for.**

## 8. Power flags connect to the rail — *checked*

A `PWR_FLAG` must be attached to the wire it flags, not floating beside it.

## 9. No overlapping or crowded symbols — *checked*

Symbol bodies keep at least **1.27 mm** clear. Stacked parts are a blocker.

## 10. A GND net needs a GND symbol — *checked*

Place the ground symbol. A net **label** reading "GND" is not a ground symbol.

## 11. Net labels sit on a stub — *checked (WARN)*

Roughly **10 mm** of wire off the pin before the label, so the net reads cleanly
instead of being jammed against the part body.

## 12. Every sheet title describes that sheet — *checked*

If you copy a sheet as a template, **rename every title**.

> Real defect: `MQ7_Sens.kicad_sch` still carried "INPUT & OUTPUT" and
> "Current sens." copied from the SMK sheet (fixed 2026-09-15). The checker now
> flags two sheets sharing a title automatically.

## 13. Notes boxes carry real content — *checked*

**What is carried over unchanged from the old design and what is new this
revision, with the source and the date.** Never `0000`, `TBD`, or `XXX`.


## 14. A one-block sheet uses A5 paper — *checked (WARN)*

*Ali, confirmed 2026-09-20, after he resized Buzzer / PushButtons / TFT_Display /
USB_C to A5 himself.*

A small sheet that only has one functional block on it should use **A5** paper,
not A4. A sheet with more than one block, or a lot of connectors, stays whatever
size actually fits it.

*Checked:* a sheet on A4 or larger holding few enough symbols to be a single
block is reported as a WARN. *Human:* whether it really is one block.

## 15. Reused power symbols are deliberate — *checked (ERROR)*

*Ali, 2026-09-20.*

It is fine to reuse the same few power symbols (a generic `+12C` or `VAA` arrow,
a generic ground symbol) for different rails and just change the **Value** text
to the real rail name — `+24V`, `+VSEN`, `GND`, `AGND`. Ali does this on
purpose. **Do not treat it as a mistake and do not "fix" it.**

The only real problem is two symbols on the **same sheet** showing the same
Value text while actually sitting on **different nets**. That one needs fixing —
check the real wiring, not the symbol name.

## 28. Default board build: 2 layers, 1.6 mm, 1 oz, lead-free HASL, green, FR4 — ***human***

*Ali, 2026-11-28. Numbered 28 instead of 16 so that Part B keeps its fixed
numbers (16–27). Ali's later rules take the next free number.*

Every new board starts from this build unless its `docs/project-brief.md` says
otherwise:

| Item | Default | Highleap (`hq/manufacturer-capabilities.md`) |
|---|---|---|
| Copper layers | **2** | both plants (Shenzhen up to 60, Jiangxi up to 26) |
| Finished thickness | **1.6 mm** | both plants; tolerance ±10% |
| Copper weight | **1 oz** outer | standard, no special process |
| Surface finish | **Lead-free HASL (HASL-LF)**, RoHS. Not leaded HASL | offered (HASL and HASL-LF) |
| Soldermask colour | **Green** | offered; green gives the smallest mask dam (0.075 mm) |
| Base material | **FR4** | conventional FR4 (e.g. Shengyi S1141) |

Set these in KiCad's **Board Setup → Physical Stackup** from the start, so the
`.kicad_pcb` and the fab notes say the same thing.

You may only go away from the default when the design needs it, for example
more layers for routing or impedance, ENIG for fine-pitch or BGA parts, or
heavier copper for current. Write the change and its reason in the fab notes and
in the project brief. **Ali approves it.** A board that differs from this table
and gives no reason is a BLOCKER at Greta's review.

*Human for now:* a script could read this from the `.kicad_pcb` stackup, but
`check_ali_rules.py` only reads schematics today.

## 29. Three routing attempts, then Ali routes it — ***process***

*Ali, 2026-12-05 (SmartPLC: DO5_HS took ten agent passes over two days and was
then finished by Ali in KiCad).*

If a net (or a short group of nets) is still unrouted after **3 attempts**, stop
and tell Ali to route it himself. Don't start a 4th attempt.

- An **attempt** is one routing pass at that net by any agent: autorouter, script
  or hand route, a re-placement made for it, or a pin swap. A pass that breaks
  other nets and gets rolled back still counts.
- Bruno numbers the attempts per net in the project's `LAYOUT_PLAN.md`. The Boss
  counts them and does the hand-off.
- The hand-off is short: the net, its two end pads, what blocks it, and the best
  partial route or segment list. Ali routes it, then the agents re-run DRC and
  carry on.

## 30. Three attempts at a DRC error, then Ali fixes it — ***process***

*Ali, 2026-12-05.*

If a DRC **error** is still there after **3 attempts** to fix it, stop and tell
Ali to fix it himself. Same counting and same hand-off as rule 29: the error
type, its position, the items involved, and what was tried. The firm's DRC
gate itself does not change: a board leaves with 0 unconnected and only the
errors Ali has accepted.

## 31. F.Adhesive and B.Adhesive are switched off — ***human***

*Ali, 2026-12-05.*

In **Board Setup → Board Editor Layers**, un-tick **F.Adhesive** and
**B.Adhesive** on every board, new or existing. We don't glue parts, so those
layers must not appear in the board file, the exports or the fab outputs. If the
board file still lists `F.Adhes`/`B.Adhes` in its `(layers …)` table, it isn't
done.

*Human for now:* a script could read the layer table from the `.kicad_pcb`, but
`check_ali_rules.py` only reads schematics today.

## 32. Routing order: high speed → medium speed → the rest → power → GND — ***process***

*Ali, 2026-12-05.*

Route nets in this order, and finish each group before you start the next:

1. **High speed first:** USB, Ethernet MDI pairs and other differential pairs,
   SPI to fast peripherals (e.g. W5500), crystal and clock lines, RF, and
   anything with an impedance or length rule.
2. **Medium speed:** I²C, UART/RS-485, CAN, PWM outputs, SPI to slow devices.
3. **The rest of the signals:** GPIO, static enables, LEDs, buttons, test points.
4. **Power:** rails, wide tracks and their via pairs.
5. **GND last:** GND tracks, pours and stitching vias.

The stackup and which layer is a plane are fixed before routing starts (rule 28).
"GND last" covers GND copper drawn on the routing layers, not the choice of a
GND plane. Greta reviews against this order: in a layout review, a fast net that
was pushed around by slower nets is a finding.

## 33. Every new or changed circuit gets a Gemini second opinion — ***process***

*Ali, 2026-12-15.* "Always deliberate with Gemini agents to have a second opinion."
*Changed by Ali, 2026-12-23:* Gemini is for new or changed circuits, not for every sheet.

**Use Gemini** for every **new or changed circuit**, and for every **PCB layout**
(layouts unchanged from 2026-12-15).

**Skip Gemini** for:
- an **exact repeat** of a circuit Gemini has already checked (same parts, values
  and connections; only the channel and reference numbers differ);
- **text-only changes** (notes, titles, order codes; the netlist connections and
  the part values are identical);
- **simple connector pages** (connectors and straight wiring, no circuit).

On a skipped page **our own check is enough** for the Boss to bring it to Ali for
approval: netlist, ERC and parts list. The Boss tells Ali that Gemini was
skipped and which of the three reasons applies. A page that mixes a skipped part
with a new or changed circuit is not skipped.

Where Gemini is used, the work is deliberated with the Gemini Desk
(`hq/gemini-team.md`) **before it goes to Ali for approval**:

1. **Iris** runs one Gemini cross-check of the sheet or layout (role `crosscheck`)
   and verifies every finding against the KiCad files / netlist herself.
2. **Klara** checks every design value set by a datasheet equation (regulators,
   references, filters, compensation, UVLO, current sense) against that part's
   own datasheet PDF in the project's `datasheets/` folder, page cited.
3. **The Boss orders both** (Bruno and Greta are subagents and cannot spawn
   them), weighs every finding, and the designer answers each one: *fixed*,
   *already known* (with the red-flag/punch-list ref) or *rejected, because …*.
   Ali sees the findings and the answers in the same report as the sheet.
4. **A second opinion, not a gate and not a review round.** The datasheet
   beats Gemini; Greta's two-round budget (`charter/workflows.md`) is unchanged
   and BLOCKERs are still hers to call.
5. **Preconditions.** The project's `CLAUDE.md` must hold `Gemini-allowed: YES`
   (only Ali adds it); if it doesn't, the Boss asks Ali before presenting the
   sheet. Datasheets the tools can't download, Ali saves into `datasheets/`.
   One Gemini pass per circuit. **If the Gemini quota runs out, new and changed
   circuits wait for it**; tell Ali, and never skip the second opinion silently.

*First done on ECU_TESTER Rev A power sheets 1–2 (2026-12-15): Klara confirmed
every TPS54360B/TPS563201 value; the Iris cross-check found a 50 V cap under a
53 V clamp, a 60 V diode with 7 V margin and a −40 V reverse FET, all fixed.*

## 34. Critical nets first, shortest traces, no sharp angles — ***process***

*Ali, 2026-12-26 (ECU_TESTER base board):* "start with most critical connections
first (the high speed and most important ones) then the other depending on the
priority, also you have to keep the traces as short as possible and not sharp
angel allowed."

- **Priority.** Rule 32 gives the order of the groups. Inside each group the most
  critical net goes first: high speed, then sensitive measuring nets, then the
  rest. Bruno or Reto writes the priority list in `LAYOUT_PLAN.md` before routing
  the group.
- **Short.** Every trace takes the shortest path the clearances, the return path
  and the other rules allow. A signal net that is much longer than its shortest
  possible connection gets a written reason or is routed again.
- **No sharp angles.** Traces bend at 45° (a 135° corner) or in an arc. No 90°
  corners and no acute angles, also not where a trace enters a pad or a via. An
  autorouter result gets the same check.

*Working numbers from the Boss, not from Ali:* "much longer" = over 1.5 times the
shortest connection and over 20 mm. A trace that branches off a straight one at
90° (a T) is not a bend, but avoid it on fast nets.

---

## 35. Save the work every 15 minutes, over the last save — ***process***

*Ali, 2026-12-28 (ECU_TESTER base board: a PC restart wiped about four hours of
routing that lived only in a temporary folder):* "every 15 min you must save your
work incase the pc reset itself and overwrite the old one (to save memory)."

- **When.** Every 15 minutes while work is running, and at the end of each run.
  A script that runs longer than 15 minutes saves its best result so far itself.
- **Where.** On disk in a folder that survives a restart: the project folder or
  `~/.cache/ton-<project>/`. Never only in `/tmp` or a session scratchpad.
- **One save per job.** The new save replaces the old one, so saves don't pile up.

*Working details from the Boss, not from Ali:* write the new save beside the old
one and then rename it over the old one, so a restart in the middle of saving
can't destroy both. The rolling save never replaces the project's own board or
schematic: that file changes only when a step has passed its check. Boards that
Ali or the Boss has checked stay in git or in their own named copy.

---

## 36. Parts sit with their chip, and Ali approves the placement before routing — ***process***

*Ali, 2026-12-29 (ECU_TESTER base board: 96 signals stayed open on four layers
because 196 of 654 small parts sat more than 15 mm from their neighbour).* Ali
approved the Boss's four-point plan and made it a rule: "these 4 points on your
plan be one of our rule design and they must add to rules as well".

1. **Fixed parts stay in place.** Connectors, relays, the MCU module, screw holes
   and the board edge are set by the box and the client. They don't move to make
   room for traces.
2. **Small parts sit with their chip.** The resistors, capacitors, diodes and
   transistors of one circuit stand together as a tight group at the chip they
   belong to. If the board is too full, the small parts and some chips move first.
3. **Ali approves the placement before any routing.** He gets a picture of the
   placement, new or changed, and no trace is drawn before his OK.
4. **We route, not Ali.** After a placement change, Bruno or Reto draws the traces
   again around the parts that moved. Ali doesn't have to draw them.

*Working details from the Boss, not from Ali:*
- Measure before asking for the OK: total ideal trace length, and how many small
  parts are more than 15 mm from the nearest part on the same signal. Each one
  that stays far away gets a written reason.
- With rule 29: when many nets are open after 3 attempts, don't hand Ali the list.
  Check the placement first, bring him a new placement, and ask for a new count of
  attempts. A single stubborn net still goes to Ali as rule 29 says.

---

# Part B — Firm engineering rules (16–27)

*Added by the Boss 2026-09-21 as 14–25; renumbered to 16–27 the same
day when Ali's own rules 14 and 15 arrived — Part A keeps his numbering, so
Part B moved. Part B numbers are fixed from here on.*

*Every one of these comes from a defect that
actually happened on a TON board and is recorded in the work log — none is
invented. Same force as Part A.*

## 16. The Value field is BOM data, not prose — *checked (WARN)*

`Value` holds the part spec only: `100k 1% 0.1W`. Explanations, justifications
and history go in a note or a custom field — never inside `Value`. A Value field
is what lands in the BOM and on the purchase order.

> Real defect: ECU_TESTER `R407` reads
> `100k 1% (EN pull-up, belt-and-suspenders over the part's internal pull-up)`.
> 88 parts on that board carry prose in `Value`.

## 17. Unit prefixes must be sane — the 1000x rule — *checked (ERROR)*

Write a value in its natural unit. `100n`, never `100000p`. Any capacitance or
inductance whose number is ≥ 1000 with a prefix attached is reported as a prefix
slip and must be rewritten.

> Real defect: DSH-SMPS-4W05 carried `C1 = 100000 nF` meaning 100 nF and
> `C3 = 10000 nF` meaning 10 nF — genuine 1000x errors found 2026-09-15, after
> the values had already been reviewed.

## 18. Designators unique and fully annotated — *checked (ERROR)*

No `R?` left anywhere, and no designator placed twice on one board. Multi-unit
parts sharing a reference across different units are legal and are not flagged.
**Run the checker on one board at a time** — a separate adapter board is a
separate project.

## 19. ERC passes clean before handoff — *CLI*

```
~/TON/scripts/kicad-cli sch erc --severity-error --exit-code-violations <root>.kicad_sch
```
Exit code 0 = clean, 5 = violations. A non-zero exit is a BLOCKER. If a
violation is genuinely acceptable, it is **excluded in the project with a
written reason** — never ignored silently.

The same principle covers the house rules: only Ali can waive one, per board,
in `house-rules-waivers.yaml` beside the schematic — the rule, the exact refs
(no wildcards), the reason, `ruled_by` and `date`. `check_ali_rules.py` then
prints those findings as `WAIVED` instead of `ERROR`, refuses a waiver missing
any field, and flags a waiver that no longer matches anything.

## 20. Schematic ↔ PCB parity before any layout review — *CLI*

```
~/TON/scripts/kicad-cli pcb drc --schematic-parity --exit-code-violations <board>.kicad_pcb
```
Layout is not reviewed by anyone until the board matches the schematic. Review
time spent on a board that disagrees with its own schematic is wasted money.

## 21. Every number is derived, never asserted — ***human***

Any electrical claim shows its arithmetic inline: inputs → formula → result,
with the datasheet section cited. "The trip point is 5.75–6.25 V" is not a
number; the divider that produces it is.

> Real defect: DSH-SMPS-4W05's OVP crowbar trip window was asserted rather than
> derived; the actual divider gave 5.91 V nominal, 5.82–6.01 V with tolerances.

## 22. Derating is stated, not assumed — ***human*** *(partly checked via rule 2)*

Every power-handling part carries its derating in the notes: passives at ≤ 50%
of rated voltage and power, electrolytics ≤ 80% of rated voltage, and any
switch, SCR or MOSFET rated for **surge** current, not just steady state.

> Real defect: the DSH-SMPS-4W05 crowbar SCR was **3.2x under-rated on current**
> (2.56 A rms for 50 ms × 3000 cycles) while being 12x over-rated on voltage.

## 23. One value, one home — ***process***

A number lives in exactly one place. Everything else **cites** it; nothing
restates it. If a value appears in a document and in the schematic, the
schematic wins and the document points at it.

> Real defect: a single efficiency figure existed as both 75.7% and 77.94%
> across the DSH-SMPS-4W05 pack, and the firm then spent 66 tasks building
> "stale value matchers" to police the copies instead of deleting them.

## 24. Decoupling is per datasheet and traceable — ***human***

Every IC power pin gets its decoupling as the datasheet specifies, and the note
cites the datasheet section. A generic 100n "because that's normal" is not a
design decision.

## 25. Test points on every rail and every probe target — ***human***

Every power rail gets a test point, plus every signal Ali will need to probe to
bring the board up. A board that cannot be debugged on the bench is not finished.

## 26. One sheet, one function — *checked (WARN)*

A sheet holds one functional block, and no more than **40 symbols**. A sheet
past that limit gets split.

> Real defect: ECU_TESTER's `activity_status_cmp.kicad_sch` holds **275
> symbols** on a single sheet. This is rule 7 (readability) made measurable.

## 27. Revisions must diff cleanly — ***process***

UUIDs are preserved across edits, and there is no mass re-annotation. A revision
whose diff touches every line hides its real change, and no reviewer can check
it. Edit the schematic; do not regenerate it.

---

# Part C — How a new rule is added

Rules are added by evidence, not by opinion. The process is deliberately short.

1. **A defect happens** and is recorded in `hq/work-log.jsonl`.
2. **Ask: is it a class or a one-off?** A one-off stays in that project's review
   report. Only a *recurring class* becomes a rule.
3. **Ask: can a script decide it?**
   - **Yes** → it is implemented in `scripts/kicad/check_ali_rules.py` **first**,
     with a fixture in `scripts/kicad/references/`, and only then written here.
     A rule with no check is a wish.
   - **No** → it is tagged ***human*** and belongs to the review round.
4. **It is numbered next in Part B.** Part B numbers are fixed; only an
   arriving Ali rule has ever shifted them (14–25 → 16–27, 2026-09-21), and
   that shift happens in Part A's favour, never the reverse.
5. **Every agent is re-briefed** by running:
   ```
   python3 scripts/check-agent-briefing.py --fix
   ```
   This is mandatory. A rule that an agent has not been told about does not
   exist. The script fails if any agent spec is missing the briefing block.

**Ali's rules always go in Part A**, keeping his numbering, and only he changes
them. Anyone may propose a Part B rule; the Boss accepts it only with a logged
defect behind it.

## Rules under consideration (not yet binding)

Nothing may be enforced from this list until it is promoted into Part B.

- **Thermal budget per board** — a stated junction-temperature margin for every
  part dissipating >100 mW. *(Blocked on: the W29 buck review's open finding —
  unquantified Tj margin — which is the defect that would justify it.)*
- **Impedance stackup confirmed in writing by the fab** before any controlled-
  impedance board is released. *(Currently a note in
  `hq/manufacturer-capabilities.md`; becomes a rule the first time a board ships
  with an unconfirmed stackup.)*
- **Connector pinout sanity** — mating-side pin 1 orientation checked against
  the mechanical drawing. *(Waiting on a real defect.)*

---

## Why this file replaces review rounds

Before: each rule was found by a human-language review, reported as a finding,
fixed, and re-reviewed — one round each, at Opus prices. ECU_TESTER reached
**round 25** this way.

Now: the script enforces 18 of these 36 rules and `kicad-cli` two more — 20 for
free, every time, before review. Greta is spent only on the ***human*** rules —
7, 21, 22, 24, 25, 28, 31 — and on the electrical design itself. Rules 29, 30,
32, 34 and 36 are process rules the Boss enforces during layout; rule 33 (Gemini
second opinion) is a process rule the Boss enforces on every new or changed
circuit and every layout; rule 35 (save every 15 minutes) binds everyone.

Measured on the real ECU_TESTER hierarchy after 25 review rounds: **831 blocking
violations in 0.22 seconds**, including 401 parts with no LCSC row.
