# Flashing TEUF (and getting back to stock)

The FM-1 has a **single flash bank and no debug header**. Installing is reliable through fm1-base's update path,
but an interrupted write has no proven recovery, so follow this page step by step.

## Before the first install

1. **Charge the FM-1** and use a data-capable USB-C cable plugged straight into the Mac (no hub).
2. **Keep a stock firmware file.** Download M-VAVE's current FM-1 firmware (`FM-1.fwsc`) from M-VAVE's site or the
   [firmware list](https://fm1-editor.com/firmware/) and keep it in `firmware/stock/` (git-ignored).
3. **Check what's running:**

   ```
   ./build.sh info
   ```

   - `FM-1_0xx`: M-VAVE's stock firmware. Fine to install over.
   - `FM1_OFFICIAL_OPEN` / `FM1_COMMUNITY_nn` (M-VAVE's FM1 Open, V10+): its updater only accepts M-VAVE's own
     packages. **Put stock firmware back first**, then install TEUF.
   - Another community firmware built on Felucca / fm1-base: fine to install over.

## Install

```
./build.sh            # app/build/teuf.fwsc
./build.sh flash      # = python3 base/tools/fm1_install.py app/build/teuf.fwsc
```

The installer finds the FM-1 over USB-MIDI, starts the update loader, writes the package, waits for the restart
and checks the identity (`FM-1_833800` for dev builds, `FM-1_8338XXYYZZ` for releases). Don't unplug until it says `done`.

If the running firmware can't be reached, put the FM-1 in **update mode**: hold **OCT− + OCT+ for 5 seconds**,
then run `./build.sh flash` again.

fm1-base's web installer (Chrome or Edge, Web MIDI) installs a `.fwsc` too:
`https://charlesvestal.github.io/fm1-base/install/`.

## Back to stock

```
python3 base/tools/fm1_install.py firmware/stock/FM-1.fwsc
```

## If something goes wrong

| Symptom | What to do |
| --- | --- |
| TEUF crashes at boot twice | fm1-base starts **safe mode**; the installer still reaches it: flash stock or a fixed build |
| A crash screen | Press a key to restart; `python3 base/tools/fm1_remote.py log` reads the crash record for a bug report |
| The install stopped half-way | Run the same install again: it finishes the write if the loader is still in update mode |
| Nothing on screen, but USB shows `4C4A:8057` | The chip's own update mode: `base/bsp/tools/fm1_rescue.sh` puts stock firmware back from a Mac |
| Nothing at all | See the [FM-1-RE recovery notes](https://github.com/AL-255/FM-1-RE) and the awesome-fm-1 recovery section |

### From M-VAVE's FM1 Open back to TEUF

FM1 Open (`FM-1_80000xx`) only accepts M-VAVE's own packages. Put stock back with M-VAVE's workbench
(`open.m-vave.com/fm1-workbench` → Device update → Recovery & force update → **Restore original V15**, which
installs `FM-1_015` and its 128 factory voices), then install TEUF over stock as above (CHOPPAH's authors did it
this way on 30 Oct 2026). The `FM-1.fwsc` on M-VAVE's file server (21 Oct 2026, md5-verified) fails fm1-base's `checkUfw` on
three small parts (types 52, 251, 161), so fm1-base's own stock restore refuses it; the workbench route works.

