# Instructions for GitHub Copilot

This is SoundAlike, a CSC 212 final project. Before helping, read:

- `CLAUDE.md`: the whole project, its rules, and who does what.
- `docs/INTERFACE_SPEC.md`: the plan for the interface (Python + Streamlit calling our C++ program).

Key rules: the k-d tree and brute-force search must stay in our own C++ (no library
nearest-neighbor code). The Python interface only finds songs by name, runs `./soundalike`,
and displays its JSON. Keep code simple and commented; we must explain every line.
Log notable AI help in `AI_USAGE.md`.
