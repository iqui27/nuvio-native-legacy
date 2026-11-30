## Summary
- Target branch: `integracao/2.1`
- Base SHA: `<short-sha>`
- Scope: <!-- describe changes and any resolved merge conflicts -->

## Spec & Issue Links
- `[spec]` IDs covered: <!-- N/A or list of IDs -->
- Issues / PRs linked: <!-- e.g. Closes #... -->

## Automated Gates (`tools/run-gates.py`)
- [ ] `python3 -I tools/run-gates.py --repo . --layer portable --base origin/integracao/2.1` (`FAIL=0`)
- [ ] `TMPDIR=/tmp python3 -I tools/run-gates.py --repo . --layer macos --base origin/integracao/2.1` (if touching C/UI)
- [ ] Module tests (`--lote-tests ...`): <!-- command & result -->

## Visual Captures & Review (required for UI / focus / motion / shader PRs)
- [ ] Before × After `1920x1080` captures attached
- [ ] Visual review (`VEREDITO OK`) attached
- [ ] Pending real-TV checks (e.g., LG C9 FPS, physical QR scan at distance): <!-- list or None -->
