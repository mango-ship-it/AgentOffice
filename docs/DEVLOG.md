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

## 2027-01-01: first full run, fake skill rejected
- Goal: Confirm the Inspector rejects a planted fake skill.
- What I did: Ran AgentOffice.Run plant in the editor.
- What Claude Code did: Checked the saved resume and verdicts, raised the HTTP connection timeout and cropped the screenshot.
- Problem and how it was fixed: Unreal warned that its 30 s connection timeout was shorter than the activity timeout. Set HttpConnectionTimeout=180 in DefaultEngine.ini (not yet confirmed by a run).
- Result: Draft 1 was sent back for "Kubernetes". Draft 2 removed it and was flagged for unmet requirements (graduation date, location and others). About 5.7k tokens in, 1.5k out, roughly 3 cents.
- What I learned (in my own words):
- Screenshot or clip: ![Send back and flag](media/send-back.png)
- Commit: "Record fake-skill test and fix HTTP timeout"

## 2027-01-01: the 3D office
- Goal: A room with two desks where box-simple characters act out the event log, made cute, bubbly and smooth.
- What I did: Asked for cute characters and smooth motion, and quit the editor for the builds.
- What Claude Code did: Added the Office code (round pastel characters, eased walking, pop-in speech bubbles, fly camera, replay with R), created Lvl_Office and made it the startup map. Checked it with screenshots; the Inspector test passes.
- Problem and how it was fixed: Text was too pale, the inbox sign hid a face and the sky showed above the walls. Darkened the text, moved the sign and raised the walls. Live mouse movement turned the camera during screenshots, so automated shots now lock it.
- What I learned (in my own words):
- Screenshot or clip: ![The office](media/office.png)
- Commit: "Add cute 3D office that acts out the event log"

## 2027-01-01: where we are
- Goal: Note the status and the next step.
- Done: Week 1 (Claude API client, Tailor, Inspector, fake skill rejected) and Week 2 (office, two desks, walking characters, events.json, reactions).
- Not checked yet: how the motion feels in Play, the fly controls, the pass stamp in the office, and the HTTP timeout fix in a live run.
- Next step: Press Play in Lvl_Office, press R to replay (free) and list anything to change. After that, Week 3 starts with the click panel for each agent.
- Still to do in Week 3: click panel, test with 3 real job postings, README with the architecture picture, 60-second demo with the made-up profile.
- What I learned (in my own words):
- Commit: "Log project status and next step"

## 2027-01-01: office feedback and next part
- Goal: Record feedback on the office and hand off to the next part.
- What I did: Tried the office in Play. I like it, and asked for an office per agent, a distinct look for each, an overhead view, no walking through walls and an Inspector who does rounds.
- What Claude Code did: Added this to PLAN.md. No code changes.
- Where we are: Weeks 1 and 2 are built. One shared office with Tailor and Inspector, driven by events.json.
- Next step: "Next up" in PLAN.md, starting with one office per agent with doorways and wall collision. Then the overhead toggle, the looks and the Inspector's rounds. Week 3 follows.
- Code to start from: Source/AgentOffice/Office (OfficeDirector builds the room, AgentCharacter builds the looks, GhostPawn is the camera). Quit the editor before building. Press R in Play to replay for free.
- What I learned (in my own words):
- Commit: "Plan separate offices and character styles"

## 2027-01-01: separate offices and styled characters
- Goal: "Next up" in PLAN.md.
- What I did: Asked for it and quit the editor for the build.
- What Claude Code did: Added a floor plan with four offices and a hall (Office/OfficeLayout), routes through doorways, camera collision, a V overhead view, four looks and the Inspector's rounds. The walls test and the Inspector test pass. Checked with screenshots and a replay.
- Problem and how it was fixed: First routes clipped corners (the search cut diagonals and the sight check only sampled points); both are now exact. Signs sank into walls and labels overlapped from overhead; signs are now flat and labels level and stacked.
- What I learned (in my own words):
- Screenshot or clip: ![Offices](media/offices.png) ![Rounds](media/rounds.png)
- Next step: Try it in Play (V, walls, motion), then Week 3: the click panel.
- Commit: "Add separate offices, character looks and Inspector rounds"

## 2027-01-01: Inspector across the hall, archer Scout, animated Z's
- Goal: Apply my feedback on the offices.
- What I did: Asked for the Inspector's office centred across from the others, a constant patrol, a dark green archer hood with bow and arrow, fixed wall labels and animated Z's.
- What Claude Code did: Moved the floor plan, made the Inspector patrol unless reviewing, redid the Scout, replaced the "z z z" bubble with up to three drifting Z's and fixed the inbox label in place. Both tests pass; checked with screenshots and a replay.
- Problem and how it was fixed: The inbox label could not be read from overhead when mounted on a wall, so it is painted on the floor beside the tray.
- What I learned (in my own words):
- Screenshot or clip: ![New layout](media/inspector-across.png)
- Next step: Try it in Play, then Week 3: the click panel.
- Commit: "Move Inspector office, add patrol, archer Scout and animated Z's"

## 2027-01-01: agent panel
- Goal: See each agent's current task, recent events and latest output.
- What I did: Chose pressing E over clicking.
- What Claude Code did: Added UI/TaskPanel (UMG built in C++), a crosshair, E to open and close, mouse wheel to scroll and a mouse pointer in the overhead view. Walls block picking. All three tests pass; checked the panel with screenshots. Pressing E itself is not tested yet.
- Problem and how it was fixed: A test variable named Tailor hid the room name, so it was renamed.
- What I learned (in my own words):
- Screenshot or clip: ![Agent panel](media/panel.png)
- Next step: Try E in Play, then test with 3 real job postings.
- Commit: "Add agent panel opened with E"

## 2027-01-01: Scout, tested on 3 real postings
- Goal: Have the Scout find the 3 test postings.
- What I did: Asked for the Scout to do the finding.
- What Claude Code did: Added Agents/ScoutAgent (public Greenhouse boards, filtering in code, Haiku to read requirements) and AgentOffice.Hunt, which runs each job through Tailor and Inspector. The office and panel show the Scout's work. Criteria are in criteria.json outside the project.
- Problem and how it was fixed: Postings are escaped twice (caught by a test). ", CA" also matched Canada, so places to avoid were added. The resume had no heading above projects, so the Inspector sent a draft back; added one.
- Result: Figma, Waymo and Verkada, all flagged, none sent back. The made-up profile is not open to California. Tokens over both hunts: Haiku 17308 in, 2213 out; Sonnet 26071 in, 5249 out.
- What I learned (in my own words):
- Screenshot or clip: ![Scout's jobs](media/scout.png)
- Next step: README with the architecture picture.
- Commit: "Add Scout agent and test on 3 real postings"

## 2027-01-01: README
- Goal: Explain the project with an architecture picture.
- What I did: Asked for the README.
- What Claude Code did: Wrote README.md with a Mermaid diagram, setup, commands, controls and privacy notes, checked against the code. The diagram and the setup steps on a fresh computer are not tested.
- Problem and how it was fixed: None.
- What I learned (in my own words):
- Screenshot or clip: none
- Next step: Record a 60-second demo with the made-up profile.
- Commit: "Write README with architecture diagram"

## 2027-01-01: demo skipped
- Goal: Update the plan.
- What I did: Skipped the 60-second demo; I will make a trailer later.
- What Claude Code did: Updated PLAN.md.
- What I learned (in my own words):
- Next step: February in PLAN.md, starting with the Editor agent.
- Commit: "Replace demo with a later trailer in the plan"

## 2027-01-01: Editor, all four agents end to end
- Goal: Build the Editor.
- What I did: Asked for it.
- What Claude Code did: Added Agents/EditorAgent between Tailor and Inspector, code checks for answers (answered, within 150 words, no numbers from nowhere), the Scout reading each posting's written questions, and the office handoffs. Ran a live hunt with all four agents.
- Problem and how it was fixed: A link box on one form was treated as a question, so those are skipped. None of the three postings asked a written question, so answering was tested with two sample questions added to job.json, then removed: one answered, the salary one left for me.
- Not checked yet: the new handoff walk in Play.
- What I learned (in my own words):
- Screenshot or clip: ![Editor's answers](media/editor.png)
- Next step: March in PLAN.md (character models, sound, notifications).
- Commit: "Add Editor agent"

## 2027-01-01: where we are
- Goal: Note the status and the next step.
- Done: Weeks 1 to 3 (demo skipped, trailer later), plus February: Scout and Editor. All four agents run end to end on real postings. Separate offices, character looks, Inspector patrol, overhead view, E panel and README are in.
- Not checked yet: motion in Play, pressing E, the Tailor to Editor to Inspector walk, and the README diagram on GitHub.
- Next step: March in PLAN.md: sound and office detail, then a notification when applications are ready. Nothing started. Decide whether to keep the current looks or move to character model packs.
- Code to start from: Source/AgentOffice (Agents, Pipeline, Office, UI). Quit the editor before building. `AgentOffice.Hunt` costs money; R replays for free.
- What I learned (in my own words):
- Commit: "Log project status and next step"

## 2027-01-01: KayKit character models
- Goal: Swap the box-built characters for a model pack with real animations.
- What I did: Chose model packs, approved the KayKit download and quit the editor for the build.
- What Claude Code did: Imported four characters from the free KayKit Adventurers 2.0 pack (CC0, Kay Lousberg, kaylousberg.com) into Content/Office/KayKit, rebuilt AgentCharacter around them with idle, nap, typing, walking and happy animations, and added the monocle, glasses, shadow face, coat and hat on top. All four tests pass; checked with screenshots and a replay.
- Problem and how it was fixed: The imported materials were not marked for skeletal meshes, so the models showed no colour; they now use a project material (M_KayKit). The monocle and glasses sat below the eyes and were raised.
- Not checked yet: how the animations feel in Play, and a packaged build.
- What I learned (in my own words):
- Screenshot or clip: ![Tailor](media/kaykit-tailor.png) ![Office](media/kaykit-office.png)
- Next step: Try it in Play (R replays for free), then sound and office detail.
- Commit: "Use KayKit models and animations for the agents"

## 2027-01-01: walk-up controls, bulletin board, inbox and form filling
- Goal: Make the office something you use: walk up and press E, set up from a board, and submit from an inbox.
- What I did: Described the interaction, board, cleaner panels, a Scout that stays stocked and a Submit button that fills the real form.
- What Claude Code did: Added the glow and prompt, card-style panels, the bulletin board with resume import, automatic top-up with a daily limit, the inbox and Tools/filler (Chrome, no packages, never presses Submit). Built and tested in a copy of the project; all four tests pass and screenshots were checked.
- Problem and how it was fixed: A new resume would have left old drafts in the inbox, so they are now rewritten and the filler refuses a mismatched name. The places field mixed search fragments with where I would work; it now shows only the latter.
- Not checked yet: clicking through in Play, a real PDF upload, automatic top-up with live model calls, and filling a real Greenhouse form (only a local test form).
- What I learned (in my own words):
- Screenshot or clip: ![Prompt](media/prompt.png) ![Board](media/board.png) ![Inbox](media/inbox.png)
- Next step: Try it in Play with my own resume, then fix what feels off. Sound and notifications are still to do.
- Commit: "Add walk-up controls, bulletin board, inbox and form filling"

## 2027-01-01: build fix
- Goal: Build the real project after quitting the editor.
- What I did: Quit the editor.
- What Claude Code did: Built it and ran the four tests, which pass.
- Problem and how it was fixed: Colour names in PanelContent clashed when the files were compiled together, which the test copy missed; renamed them.
- What I learned (in my own words):
- Commit: "Fix colour name clash in the panel code"

## 2027-01-01: resume upload fix
- Goal: Make "Upload resume" open a file chooser.
- What I did: Found that upload did not work.
- What Claude Code did: Passed the AppleScript as a file, brought the chooser to the front and added a test. All five tests pass in the real project.
- Problem and how it was fixed: The engine splits arguments on spaces, which broke the nested quotes in the chooser command.
- Not checked yet: choosing a real file in Play.
- What I learned (in my own words):
- Commit: "Fix the resume file chooser"

## 2027-01-01: paused, where we are
- Goal: Put a pin in it and record the next step.
- Done: KayKit characters, glow and "press E" prompt, card panels, bulletin board with resume upload, automatic top-up, inbox and a first form filler. All five tests pass.
- Not checked yet: clicking through in Play, choosing a real resume and reading a PDF, automatic top-up with live model calls, and a real Greenhouse form.
- Next step, first thing next session: after I press Submit, the Claude Inspector agent opens Google Chrome and controls it, filling out the application in the background with my info and resume. Then I press Submit application in Chrome.
- Where it starts from: Tools/filler/fill.mjs and Pipeline/Filler.cpp. Today a fixed script (no model) fills Greenhouse forms only and brings the Chrome window to the front. Still needed: the Inspector (Claude) deciding what goes in each field, working in the background, and never pressing the final button.
- What I learned (in my own words):
- Commit: "Record the next step: Inspector fills applications in Chrome"
