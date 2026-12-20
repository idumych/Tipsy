# Tipsy test plan (Renku OS)

Run on the installed package, in a Renku OS VM installed onto a 20 GB disk.

1. Delete `~/config/settings/Tipsy_settings`, start Tipsy from Deskbar: the
   "Before you start" notice shows; Quit ends the app, Accept opens the window
   and Settings beside it.
2. Settings: type a weight, switch kilograms/pounds (the value converts, the
   window keeps its width), pick Male/Female; the window updates at once.
   Defaults and Revert enable only when they would change something.
3. Press + three times: "3 standard drinks"; the estimate matches
   0.806 × drinks × 1.2 / (body water × kg) − metabolism × hours. − and the
   Drinks menu work; Alt+, opens Settings; Alt+Q quits.
4. Drag the handle onto the Desktop: a replicant with the same figures and
   dark +/− labels. Its + changes the window too.
5. Quit the app: the replicant still works. Right-click → Settings… starts
   Tipsy with Settings in front; Open Tipsy starts it with the window.
6. Dragger menu → About Tipsy… opens About inside Tracker.
7. Restart Tracker (`hey Tracker quit`) and reboot: the replicant comes back.
8. Dragger menu → Remove replicant: it goes, Tracker keeps running.
9. With a replicant on the Desktop, upgrade the package and then uninstall it:
   no crash; after a Tracker restart the replicant is gone without an error.

## VitruvianOS

Install with `sudo apt install ./tipsy_<V>-1_<arch>.deb`; the command key is Ctrl.
Run steps 1–6 and 8 as above. In step 4, check the journal
(`journalctl --user | grep instantiate`) shows no "Could not load add-on": the
app is linked as a runnable add-on there, and a plain PIE executable can't be
loaded. On the emulated arm64 VM, steps 1–3 are enough; drag the replicant out
if the display allows.
