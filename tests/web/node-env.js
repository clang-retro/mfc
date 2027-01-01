// Gives a test in Node.js what a test on Linux has: the WINPORT_ and
// MFC_ environment variables.
// The test is linked with NODERAWFS, so it uses the real disk.
Module.preRun = Module.preRun || [];
Module.preRun.push(() => {
  for (const [k, v] of Object.entries(process.env))
    if (k.startsWith('WINPORT_') || k.startsWith('MFC_')) ENV[k] = v;
});
