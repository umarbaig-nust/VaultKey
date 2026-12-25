cl /nologo /std:c++17 /EHsc /W4 /Od /Zi /DUNICODE /D_UNICODE /D_DEBUG /MDd main.cpp /Fe:VaultKey.exe /link /SUBSYSTEM:WINDOWS user32.lib wtsapi32.lib bcrypt.lib crypt32.lib
