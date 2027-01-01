# Devlog

## 2027-01-01: project setup
- Goal: Get the Unreal C++ project running and under version control.
- What I did: Installed Unreal and Xcode 27.3, created the AgentOffice Third Person C++ project, opened it in the editor, took a screenshot and created the GitHub repo.
- What Claude Code did: Saved the latest PLAN.md, added to the .gitignore, set up Git LFS for .uasset and .umap, checked for keys and personal info, made the first project commit and pushed to main.
- Problem and how it was fixed: The repo already had an initial commit (README and .gitignore), so the folder was connected on top of it instead of overwriting it. The project's PLAN.md was an older copy and was replaced.
- What I learned (in my own words):
- Screenshot or clip: ![Editor on first open](media/start.png)
- Commit: "Add Unreal project, plan and devlog"

## 2027-01-01: sample profile
- Goal: A made-up master profile to test Tailor and Inspector.
- What I did: Asked for a draft.
- What Claude Code did: Wrote profile.json (fictional person) outside the project folder and checked that it is valid JSON.
- Problem and how it was fixed: None.
- What I learned (in my own words):
- Screenshot or clip: none
- Commit: "Log sample profile step"

## 2027-01-01: first model call (code)
- Goal: Call the hosted Claude API from C++.
- What I did: Chose the hosted Claude API.
- What Claude Code did: Added Llm/LlmClient, the AgentOffice.TestLlm console command and the HTTP and Json modules. Built the editor target successfully.
- Problem and how it was fixed: None so far. The live call is not tested yet; it needs my API key.
- What I learned (in my own words):
- Screenshot or clip: none
- Commit: "Add Claude API client and test command"

## 2027-01-01: first live model call
- Goal: Prove the C++ client can call Claude.
- What I did: Created an API key, saved it outside the project, restarted the editor and ran AgentOffice.TestLlm.
- What Claude Code did: Walked me through the setup and cropped the screenshot.
- Problem and how it was fixed: None. Haiku 5.5 replied "Hello from AgentOffice" (26 tokens in, 12 out).
- What I learned (in my own words):
- Screenshot or clip: ![TestLlm passing](media/first-model-call.png)
- Commit: "Record first live model call"

## 2027-01-01: Tailor and Inspector
- Goal: Tailor a resume to one real job posting and have the Inspector check it.
- What I did: Sent a link to a posting and quit the editor for the rebuild.
- What Claude Code did: Added EventLog, Tailor, Inspector, Pipeline, the AgentOffice.Run command and a test for the Inspector's code checks. The test passes. The job record is kept outside the repo.
- Problem and how it was fixed: The open editor kept the old module, so the test was not found. Quitting the editor and rebuilding fixed it.
- What I learned (in my own words):
- Screenshot or clip: none yet (live run not done)
- Commit: "Add Tailor, Inspector and pipeline"
