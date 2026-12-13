<!-- Minimum Git commands for teammates who are new to Git. -->
# Git cheat sheet

```bash
git clone <repo-url>                  # once: get the project
git checkout develop && git pull      # every day: get latest work
git checkout -b feature/minheap       # new branch for YOUR task
git status                            # what changed?
git add src/core/ds/MinHeap.h         # stage specific files
git commit -m "feat(ds): add MinHeap" # save a snapshot
git push -u origin feature/minheap    # upload branch, then open a Pull Request
```

Rules:
- Never push directly to `main` or `develop`; use a branch + Pull Request.
- One branch per task. Commit small and often.
- Pull `develop` before starting work each day.
- Commit message: `type(scope): description` (types: feat, fix, test, docs, refactor, chore).
- Merge conflict? Do not panic: ask a teammate before choosing "accept all".
