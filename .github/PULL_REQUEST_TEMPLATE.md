## What does this change?

## Why?

Closes #

## Checklist

- [ ] `build.bat` and `build_admin.bat` compile with no `/W4` warnings
- [ ] Tested by hand on a **throwaway** VeraCrypt container
- [ ] Secrets stay in `SecureString` / `SecureBytes` and are wiped after use
- [ ] No secrets in logs or debug output
- [ ] README / CHANGELOG updated if behaviour changed
