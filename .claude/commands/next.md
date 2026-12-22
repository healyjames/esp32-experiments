---
description: Build the next step of the current experiment together, with explanations
argument-hint: [experiment name, or feedback on the last step]
disable-model-invocation: true
---

# Next step

Input: $ARGUMENTS

Find the experiments/*/plan.md with unticked steps. If there are several, ask which one. If there are none, say so and suggest /signoff (steps done, no quiz result yet) or /begin. If the input is feedback, deal with that first.

Do exactly **one** step, then stop.

## 1. Before building

In a few sentences: what this step does, the new idea behind it, and how it fits with the last step. Then ask one short prediction question ("what do you think happens if...?") and wait for the answer. If they say skip, carry on.

## 2. Build

- **Wiring first**, if the step has any. USB unplugged. Give one connection at a time from the plan's table, with the reason for each. Wait until they say it is wired and checked.
- **Code**: write the smallest change that does the step. On the first step, add the [env:NAME] section to platformio.ini, copying board-info. Where there is a small piece they could write themselves (a line or two using something already covered), leave it for them with a hint, and review what they write. Offer it, do not insist.
- **Compile** it yourself and fix any errors. Explain an error if it teaches something.

## 3. Explain the change

Walk through the diff in the order it runs, with file and line references. For each part: what it does, why it is needed, and what would go wrong without it. Link the code to the physical circuit. Ask if anything is unclear, and answer before moving on.

## 4. Prove it

Give them the flash and watch command and what they should see. They run it, because the board may need its BOOT button held. Wait for what they saw. If it fails, debug together: have them suggest a cause first, then check the simplest things (power, wiring, pin number, port).

## 5. Record and stop

Only once they confirm it works, tick the step in plan.md and add a line under it: what was seen, and anything that differed from the plan. If the plan needs to change, say so and agree it with them.

Finish with a one-line recap and either "Run /next for step N" or, after the last step, "Run /signoff for the quiz." Do not start the next step or commit.
