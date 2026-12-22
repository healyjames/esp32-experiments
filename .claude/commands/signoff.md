---
description: Finish an experiment with a quiz on what was built, then offer to commit
argument-hint: [experiment name]
disable-model-invocation: true
---

# Sign-off

Experiment: $ARGUMENTS

Use the named experiment, or the one whose steps are all ticked with no "Quiz result" section. If steps are still open, list them and ask whether to go back to /next or sign off early.

## 1. Prepare

Read the plan and the finished code, and compile it. If it does not compile, fix that together first. Do not summarise the build yet: that would give away the answers.

## 2. Quiz

Ask five questions, **one at a time**, waiting for each answer. Base them on this build, not on general trivia, and mix:

- what a specific piece of the code does and why it is there
- the electronics: a pin choice, a resistor value, a voltage
- "what would happen if...": a changed value, a missing wire, a removed line
- a fault to diagnose from its symptoms
- a small change they would make to get a new behaviour

Prefer open questions over multiple choice. Do not hint at the answer in the question.

After each answer, say plainly whether it was right, partly right or wrong. Do not call a vague answer correct: ask a follow-up. If it was wrong, give a hint and let them try once more, then explain it with reference to the code or circuit. If they say they do not know, explain it and come back to it later with a different question.

## 3. Wrap up

Give the score honestly, what they clearly understand, and what to revisit. If two or more answers were still wrong after the retry, go over those ideas and ask a fresh question on each before finishing.

Add a "Quiz result" section to plan.md: date, score, solid topics, shaky topics. The next /begin reads it.

Then show git status and offer to commit the experiment. Commit only if they say yes, adding files by name. Push only if they ask. Suggest one follow-on experiment that uses a shaky topic.
