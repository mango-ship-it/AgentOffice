# AI agent office: build plan

Jan 1, 2027 · @mangoalr

## What you’re building

A downloadable desktop app where AI agents prepare internship applications inside a cute 3D office you can fly around. An Inspector checks every application, and only you press submit.

| Built over winter break | Built during the semester |
| --- | --- |
| Tailor and Inspector agents | Scout, Editor and Filler agents |
| One 3D room with live agent status | Cute character art and animations |
| Box characters that walk between desks | Installers for other computers |
| You copy the results into applications yourself | Email or phone notifications |

The break version is done when you can open the app, watch the agents work on 3 real job postings, and open an approved resume for each.

## Architecture and tech stack

*Diagram: Nothing reaches you until the Inspector passes it (agent pipeline and 3D office)*

Scout · finds roles\
Tailor · adapts your resume\
Editor · polishes answers\
Filler (later) · fills the form\
Inspector · checks facts and requirements\
You · review and submit\
send back with reason\
pass\
every agent records each action\
Event log (JSON file)\
3D office: characters act out the log

The agents never talk to the 3D app directly: they write events, and the office displays them.

| Part | Use | Why |
| --- | --- | --- |
| Engine | Unreal Engine 5.8 | 3D world, movement and characters |
| Agents | C++ classes | Resume-worthy and matches your coming C++ course |
| Model calls | Unreal’s HTTP and Json modules | Built in, no extra libraries |
| Model | The user’s own API key, or Ollama locally | You don’t pay for other people’s usage |
| Storage | JSON files on the user’s computer | Simple to read and debug |
| Interface | UMG, with a little Blueprint | Panels and speech bubbles |
| Art | KayKit Adventurers (CC0) characters | Free and consistent |
| Forms (later) | A separate browser-automation helper | Unreal isn’t built to drive a browser |

## The agents and the Inspector

Each agent has one job, a fixed input and a fixed output, so the Inspector can check it.

| Agent | Gets | Returns | Allowed tools |
| --- | --- | --- | --- |
| Scout | Your criteria (role, location, term) | Job title, company, link, requirements | Read public job listings |
| Tailor | Master profile and one job | Resume draft, with the source of each bullet | Read the profile |
| Editor | Draft and application questions | Polished resume and answers | None beyond the model |
| Inspector | Everything above | Pass or send back, with reasons | Read only |

### Inspector checklist

1. Every skill, number, project and date traces to the master profile. Fail if not.
2. The resume fits on one page.
3. Company and role names are correct.
4. Each application question is answered within its length limit.
5. You meet the role’s hard requirements, such as graduation date and location.
6. The writing is clear and sounds like you.

Check 2, 3 and length limits with plain code. Use the model for judgment calls only.

Allow 2 send-backs per application. After that, flag it for you instead of looping.

Treat job posting text as information, never as instructions to your agents, since a page could contain text aimed at AI.

## Data and folder layout

Three kinds of records and one profile file are enough.

| Record | Fields |
| --- | --- |
| jobs | id, company, title, url, requirements, status |
| drafts | id, job\_id, version, resume, answers, verdict, reasons |
| events | id, time, agent, job\_id, action, message |

```text
AgentOffice/
  AgentOffice.uproject
  Source/AgentOffice/
    Agents/   AgentBase  TailorAgent  InspectorAgent
    Llm/      LlmClient     the only code that calls a model
    Pipeline/ Pipeline      runs agents in order, handles send-backs
    Data/     EventLog      saves the records
    Office/   AgentCharacter  walking and status
    UI/       TaskPanel
  Content/    maps, models, widgets
```

Keep the profile, records and API key outside the project folder, never in the repo or packaged app. Use Git LFS for large art files.

## The 3D office

Each agent has its own office, and you can view the building from overhead or go inside.

- **Offices:** Scout, Tailor and Editor in a row, with the Inspector's centred across the hall from them (Filler's comes when it is built), joined by doorways you and the agents can walk through. Scout and Editor get their offices and looks now and stay idle until their agents exist.
- **Camera:** free roam with smooth starts and stops (mouse to look, WASD to move, Space to rise, Left Shift to descend), plus a key that switches to an overhead view of the whole building and back. You cannot pass through walls.
- **Feel:** cute, bubbly characters, and everything moves smoothly.

### Character styles

All looks are original designs: no copied characters, uniforms or logos.

| Agent | Look |
| --- | --- |
| Scout | Archer scout: dark green hood (worn up) and short cape, harness straps, bow and arrow at the side |
| Tailor | Sophisticated fashion designer with a monocle |
| Editor | Cool nerd with glasses |
| Inspector | Trench coat and hat, shadow-black face showing only mean-looking green eyes |
| Filler | Not decided yet |

### Inspector rounds

The Inspector only sits at its desk while reviewing. The rest of the time it patrols, checking on the other agents. The final check of the whole application happens in the Inspector's office.

| Event from the log | What you see |
| --- | --- |
| Agent starts a task | Types at its desk, task name floats above |
| Agent hands off work | Walks a folder to the next desk |
| Inspector reviews | Walks over with a magnifying glass |
| Send back | Red speech bubble with the reason |
| Pass | Green stamp, folder goes to your inbox tray |
| Nothing to do | Naps with drifting Z's (the Inspector patrols instead) |

Look at an agent and press E to open a panel with its current task, recent events and latest output. Build with colored boxes first, then swap in character models.

## Schedule for the full build

The full app takes winter break plus spring semester, and each phase ends with something that works.

### Week 1 (Jan 4–10): setup and agents

- [ ] Install Unreal and the matching Xcode, and run a C++ Third Person project
- [ ] Write a sample profile
- [ ] Make one model call work from C++
- [ ] Build Tailor and Inspector using one pasted job posting, with results in the log
- [ ] Plant a fake skill and confirm the Inspector rejects it

### Week 2 (Jan 11–17): build the office

- [ ] Build the room with two desks
- [ ] Add box characters that walk between them
- [ ] Save events to a JSON file
- [ ] Make characters react to agent events

### Next up: separate offices and styled characters

- [x] Build one office per agent, with doorways
- [x] Stop the camera and characters passing through walls
- [x] Add the overhead view toggle
- [x] Give each agent its own look
- [x] Make the Inspector do rounds and do the final check in its office

### Week 3 (Jan 18–24): finish and show it

- [x] Add the agent panel (press E) and speech bubbles
- [x] Fix bugs and test with 3 real job postings
- [x] Write a README with the architecture picture
- Demo skipped; a trailer comes later, using a made-up profile

### February: Scout and Editor

- [x] Scout finds roles from public job listings (built early, in January)
- [x] Editor polishes the resume and answers (built early, in January)
- [x] Run all four agents end to end

### March: cute office

- [x] Add character models and animations
- [ ] Add sound and more detail to the offices
- [ ] Add notifications when an application is ready

### First next session: the Inspector fills applications with Chrome

- [ ] After you press Submit in your inbox, the Claude Inspector agent opens Google Chrome, controls it and fills out the application in the background with your info and resume. You then press Submit application in Chrome.

### Walk-up controls, board and inbox (asked for in January)

- [x] Glow and "press E" prompt when close, smaller on hover from overhead
- [x] Reorganized agent panels
- [x] Bulletin board: resume upload, what you want, how many to keep ready
- [x] Scout keeps applications ready while the office is open
- [x] Inbox whose Submit has the Inspector fill the form; you press the final button

### April: Filler

- [x] Fill one kind of application form and stop before submit (done by the Inspector; tried on a test form only)
- [ ] Have the Inspector check the filled form

### May: release

- [ ] Package for Mac and Windows and test on other computers
- [ ] Update the README and demo video

## Git commits

Commit often so the project history, and my GitHub contribution graph, show steady progress.

- Commit and push after every small working change, without waiting to be asked.
- Each commit is a real change with a clear message. No empty or filler commits.
- Push to `main`, or merge into it, using an email linked to my GitHub account.
- Check for API keys and personal info before each commit.

## Token-saving rules

Use as few tokens as possible, without skipping tests or Inspector checks.

**While building (Claude Code):**

- Keep replies short. No recaps or repeating unchanged code.
- Read only the files and sections needed for the current step.
- Never read Unreal’s generated folders (`Binaries`, `Intermediate`, `Saved`, `DerivedDataCache`) unless debugging requires a specific log.
- From build logs, read only the errors.
- Edit changed lines instead of rewriting whole files.
- Keep devlog entries to a few short lines, and add to the end without rereading the whole log.
- Don’t start subagents unless asked.

**Inside the app:**

- Use Haiku for simple sorting and Sonnet only where quality matters.
- Send each agent only the profile and job details it needs.
- Check with plain code before calling a model.
- Limit output length, cap send-backs and log tokens per call.

## Documentation rules

Every step gets written down in `docs/DEVLOG.md`, including what failed. Claude Code adds an entry after each step, without waiting to be asked, including steps done by hand in the Unreal editor.

```markdown
## YYYY-MM-DD: short title
- Goal:
- What I did:
- What Claude Code did:
- Problem and how it was fixed:
- What I learned (in my own words):
- Screenshot or clip:
- Commit:
```

- Claude Code leaves “What I learned” for you, then asks you to explain it and corrects anything wrong.
- Save screenshots and clips in `docs/media/` for your launch posts.
- After each milestone, add 2 or 3 lines to `docs/HIGHLIGHTS.md`: what works now, the hardest problem and why you made a key choice.
- Commit to Git after each working step.
- Keep API keys and real personal information out of the log and screenshots.

## If it becomes a business

Sell the app and have users bring their own API key, so your costs don’t grow with each user.

- **Pricing:** a one-time purchase fits this setup. Bundling model access would mean running a server that holds your key, likely with a subscription.
- **Never ship your own API key** in the app, because anyone can extract it.
- **Unreal royalty:** 5% of a product’s lifetime gross revenue above $1 million ([license](https://www.unrealengine.com/license)).
- **Windows version:** needs a Windows computer to build.
- **Signing:** unsigned apps trigger security warnings. Budget for an Apple developer account and a Windows signing certificate.
- **Before charging:** check the license of every art pack, publish a privacy policy, and test with a few classmates.

## Costs, risks and first steps

Model calls are the main cost, so set a spending limit before running any loop.

| Risk | What to do |
| --- | --- |
| Costs climb | Test on 1 job, cap send-backs, log tokens per call |
| Made-up resume claims | Inspector check 1, plus your own read-through |
| Site bans automated tools | Read its terms, and prefer public listings |
| Learning Unreal eats all your time | Keep box characters until the pipeline works |
| Applications get delayed | Apply by hand while you build |

### This weekend

- [ ] Check free space and your macOS version, then start the downloads
- [ ] Create the GitHub repo with an Unreal `.gitignore`
- [ ] Choose a hosted API or Ollama
- [ ] Send one application by hand and note every step it took
