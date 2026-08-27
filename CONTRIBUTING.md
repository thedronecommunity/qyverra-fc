# Contributing

This started as a WhatsApp group, so treat it like that rather than a corporate
repo.

The board is in `hardware/` and the code is in `firmware/`. Same rules apply to
both, with one extra note per side at the bottom.

## Good contributions

- Fixing something that is wrong in the docs. Genuinely as valuable as code.
- A bug report with the board revision, what you did, and what happened.
- A tuning profile that worked, on a frame you can describe.
- A photo of something you built from these files.

## Before you open a pull request

- Say what you actually tested on. "Untested, compiles" is fine. Not saying is
  not.
- Keep it to one thing at a time.
- Match the surrounding style rather than reformatting a file you touched.

## Reporting a bug

Board revision, what you expected, what happened, and the serial log if you have
one. "It does not work" gives nobody anything to go on.

## Safety

Somebody is going to run this with propellers on.

If you spot something that could hurt a person or destroy hardware, open an
issue straight away rather than sitting on it until you have a fix.

**Firmware:** do not send a pull request touching arming, failsafe or motor
output without saying clearly whether you have flown it.

**Hardware:** if you change the schematic, update the pinout table in
`hardware/README.md` in the same commit. A pinout that lags the schematic is
worse than no pinout at all. One known issue, so nobody has to find it the hard
way: the battery input has no reverse polarity protection.
