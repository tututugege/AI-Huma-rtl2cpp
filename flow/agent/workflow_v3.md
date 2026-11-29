## Workflow

1. Read docs/AGENT_GUIDE.md, your skeleton `<Name>.h`, `gen/<Name>_ports.h`, `gen/<Name>_deps.txt` and the RTL files
   of your unit (`rtl_files.json`), in a few large chunks (e.g. `sed -E 's#//.*##' rtl/FILE.sv | sed -n '1,400p'`), not
   line by line.
2. Write each region's code to a file under `scratch/` and put it in place with
   `python3 scripts/fill_region3.py <Name> registers|tmp|helpers|state|ph0|ph1|...|next scratch/<file>`. Write long
   regions in a few pieces (one `cat <<'EOF'` per piece), so no single reply gets too long.
3. Run the checks named in the task, one at a time; fix what they report; repeat until every check reports 0 failing.
4. Then finish with `echo COMPLETE_TASK_AND_SUBMIT_FINAL_OUTPUT`.
