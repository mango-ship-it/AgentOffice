# AgentOffice

AI agents that prepare internship applications inside a cute 3D office you can fly around. An Inspector checks every resume against your profile, and nothing is submitted for you.

![The office from overhead](docs/media/inspector-across.png)

## How it works

```mermaid
flowchart TD
    Boards[Public Greenhouse job boards] --> Scout
    Scout[Scout: finds internships] -->|job and requirements| Tailor
    Profile[(Your profile)] --> Tailor
    Tailor[Tailor: writes a one-page resume] -->|draft with a source for every bullet| Editor
    Editor[Editor: polishes and answers questions] --> Inspector
    Profile --> Editor
    Profile --> Inspector
    Inspector{Inspector: checks facts and requirements}
    Inspector -->|send back with reasons, at most twice| Tailor
    Inspector -->|pass or flagged| You[You: review and submit]

    Scout -.-> Log[(events.json)]
    Tailor -.-> Log
    Editor -.-> Log
    Inspector -.-> Log
    Log -.-> Office[3D office acts it out]
```

The agents never talk to the 3D office. They write events, and the office displays them, so a run can be replayed for free.

| Agent | What it does | Model |
| --- | --- | --- |
| Scout | Filters listings in plain code, then reads the best matches for requirements | Claude Haiku 5.5 |
| Tailor | Writes a resume using only facts from your profile | Claude Sonnet 5.6 |
| Editor | Tightens the wording and answers the posting's written questions. Anything your profile can't answer is left for you | Claude Sonnet 5.6 |
| Inspector | Checks skills, numbers, length, names, dates, places and answers in code, then asks the model for judgment calls | Claude Sonnet 5.6 |



| Key | Action |
| --- | --- |
| Mouse, WASD | Look and fly |
| Space, Left Shift | Up and down |
| V | Overhead view |
| E | Talk to the agent you are next to, or open your board or inbox |
| R | Replay the latest hunt or run (free) |

## Using it

- **Your board** (left side of the hall) opens on first start. Upload a resume (PDF or text), say what you want, and set how many applications to keep ready.
- **Keep searching** has the agents top up your inbox while the office is open, up to a daily limit. Each application uses your API credit.
- **Your inbox** lists what is ready. Submit opens the posting's Greenhouse form in a separate Chrome window and fills it in. It never presses the final Submit button. This needs a Mac with Google Chrome and Node 22 or later.

## Status

An early, personal project. See the [plan](PLAN.md), the [devlog](docs/DEVLOG.md) and the [highlights](docs/HIGHLIGHTS.md).
