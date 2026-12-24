; SPDX-License-Identifier: GPL-3.0-or-later
; A setup file opens in the application. Part of the installer that CPack makes (packaging/windows.cmake).
WriteRegStr HKLM "Software\Classes\.ejconfig" "" "FieldTest.Setup"
WriteRegStr HKLM "Software\Classes\FieldTest.Setup" "" "Field Test setup"
WriteRegStr HKLM "Software\Classes\FieldTest.Setup\DefaultIcon" "" "$INSTDIR\bin\field-test.exe,0"
WriteRegStr HKLM "Software\Classes\FieldTest.Setup\shell\open\command" "" '"$INSTDIR\bin\field-test.exe" "%1"'
; Tells the desktop that the types have changed (SHCNE_ASSOCCHANGED).
System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
