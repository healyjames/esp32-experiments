---
description: Start a new experiment - research it and write a plan to approve
argument-hint: <what you want to build or learn>
disable-model-invocation: true
---

# Begin an experiment

Idea: $ARGUMENTS

If the idea is empty, ask what they want to build and stop.

## 1. Look at where they are

Check git status and mention any unfinished work. Read the existing experiments/*/plan.md files: unfinished steps, and the "Quiz result" sections, which show what they know and what was shaky. Build on that.

## 2. Ask what you need

Ask at most three short questions in one go, only if the answers change the plan. The usual one is which parts they already have. Wait for the answers.

## 3. Research

Search the web for each part's datasheet or a reputable guide, the wiring, and a maintained library if one is needed. Check every voltage, current and pin choice against the safety rules in CLAUDE.md. Keep the source links.

## 4. Write the plan

Pick a short kebab-case name and write experiments/NAME/plan.md. Never overwrite an existing plan. Use these sections:

- **Goal**: what it will do when finished.
- **What you will learn**: two to four concepts, electronics as well as code.
- **Parts**: with values, and what to buy if something is missing.
- **Wiring**: a table of from, to, and why, plus any resistor calculation. Write "none" if there is no wiring.
- **Steps**: three to six checkboxes. Each is one small thing that can be seen working, with the concept it teaches and how we will prove it works. Start with the smallest thing that gives a visible result.
- **Risks**: what could damage a part or confuse a beginner.
- **Sources**: the links used.

Write no code, and leave platformio.ini alone.

## 5. Present it

Summarise the plan in the chat in plain English: the idea, the parts, the steps. Ask what they want to change. End with: "Happy with it? Run /next to start step 1." Then stop.
