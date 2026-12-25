cl /nologo /std:c++17 /EHsc /W4 /O2 /DUNICODE /D_UNICODE main.cpp /Fe:VaultKey.exe /link /SUBSYSTEM:WINDOWS user32.lib wtsapi32.lib bcrypt.lib crypt32.lib
