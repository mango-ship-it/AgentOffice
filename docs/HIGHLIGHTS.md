# Highlights

## 2027-01-01: first model call from C++
- Works now: the Unreal app calls the Claude API and logs the reply and token counts.
- Key choice: the API key is read from a file outside the project, so it can't be committed or packaged.

## 2027-01-01: Tailor and Inspector work end to end
- Works now: a real posting goes in, Tailor drafts a resume, and the Inspector sends back a fake skill and flags unmet requirements.
- Key choice: dates, places and skill names are checked with plain code, so the model is only paid for judgment calls.

## 2027-01-01: the office is alive
- Works now: two round characters write, review, send back and deliver by reading events.json.
- Key choice: the office only reads the log, so a past run can be replayed for free.
