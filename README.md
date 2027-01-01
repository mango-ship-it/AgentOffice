# AgentOffice

AI agents that prepare internship applications inside a cute 3D office you can fly around. An Inspector checks every resume against your profile, and nothing is submitted for you.

![The office from overhead](docs/media/inspector-across.png)

## How it works

```mermaid
flowchart TD
    Boards[Public Greenhouse job boards] --> Scout
    Scout[Scout: finds internships] -->|job and requirements| Tailor
    Profile[(Your profile)] --> Tailor
    Tailor[Tailor: writes a one-page resume] -->|draft with a source for every bullet| Inspector
    Profile --> Inspector
    Inspector{Inspector: checks facts and requirements}
    Inspector -->|send back with reasons, at most twice| Tailor
    Inspector -->|pass or flagged| You[You: review and submit]

    Scout -.-> Log[(events.json)]
    Tailor -.-> Log
    Inspector -.-> Log
    Log -.-> Office[3D office acts it out]
```

The agents never talk to the 3D office. They write events, and the office displays them, so a run can be replayed for free.

| Agent | What it does | Model |
| --- | --- | --- |
| Scout | Filters listings in plain code, then reads the best matches for requirements | Claude Haiku 5.5 |
| Tailor | Writes a resume using only facts from your profile | Claude Sonnet 5.6 |
| Inspector | Checks skills, numbers, length, names, dates and places in code, then asks the model for judgment calls | Claude Sonnet 5.6 |
| Editor | Not built yet. It has an office and naps. | |

## Setup

You need a Mac with Unreal Engine 5.9, Xcode, Git LFS and your own [Claude API key](https://platform.claude.com/). Other platforms are untested.

```bash
git lfs install
git clone https://github.com/mango-ship-it/AgentOffice.git
```

Create a folder named `AgentOfficeData` in your Documents folder, outside the project, with two files:

- `api_key.txt`: your API key. The `ANTHROPIC_API_KEY` environment variable also works.
- `profile.json`: your facts. This made-up example shows the fields:

```json
{
  "name": "Alex Rivera",
  "email": "alex.rivera@example.com",
  "phone": "555-0142",
  "location": "Columbus, OH",
  "open_to": ["Remote", "Columbus, OH"],
  "education": [{ "school": "Lakeview State University", "degree": "B.S. Computer Science", "graduation": "2029-05" }],
  "skills": { "languages": ["Python", "Java"], "tools": ["Git", "SQLite"] },
  "projects": [{ "name": "Study Timer", "dates": "2026-02 to 2026-04", "facts": ["Wrote 12 unit tests"] }],
  "experience": [{ "title": "Peer Tutor", "organization": "Learning Center", "dates": "2026-08 to present", "facts": ["Tutors intro programming students 6 hours a week"] }],
  "writing_sample": "I like building small tools that fix something that annoys me."
}
```

Open `AgentOffice.uproject` and let it build.

## Use

Press Play, then type a command in the Cmd box. Commands that run agents use your API key and cost money.

| Command | What it does |
| --- | --- |
| `AgentOffice.Hunt` | Scout finds internships, then Tailor and Inspector work through each one |
| `AgentOffice.Run` | Tailor and Inspector work on `job.json`, a posting you write yourself |
| `AgentOffice.Run plant` | Same, with a fake skill planted to show the Inspector rejecting it |
| `AgentOffice.TestLlm` | One cheap call to check your key |

On its first hunt the Scout writes `criteria.json` to the same folder. Edit it to change keywords, places, how many jobs, and which company boards to search. Resumes are saved there too.

| Key | Action |
| --- | --- |
| Mouse, WASD | Look and fly |
| Space, Left Shift | Up and down |
| V | Overhead view |
| E | Open the panel of the agent you are looking at |
| R | Replay the latest hunt or run (free) |

![The Scout's panel](docs/media/scout.png)

## Privacy

Your profile and API key stay outside the project folder, so they are never committed or packaged. Your name, email and phone number are left out of what is sent to the model; the rest of your profile and the job posting are sent to Anthropic's API. Job postings are treated as information, never as instructions.

## Tests

In the editor, open Tools, then Test Automation, and run the `AgentOffice` group. The tests make no model or network calls.

## Status

An early, personal project. See the [plan](PLAN.md), the [devlog](docs/DEVLOG.md) and the [highlights](docs/HIGHLIGHTS.md).
