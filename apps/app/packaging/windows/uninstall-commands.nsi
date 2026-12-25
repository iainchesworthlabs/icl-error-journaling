; SPDX-License-Identifier: GPL-3.0-or-later
; Removes what install-commands.nsi wrote. The extension is left alone when another program has it by now.
DeleteRegKey HKLM "Software\Classes\FieldTest.Setup"
ReadRegStr $0 HKLM "Software\Classes\.ejconfig" ""
StrCmp $0 "FieldTest.Setup" 0 +2
DeleteRegKey HKLM "Software\Classes\.ejconfig"
System::Call 'shell32::SHChangeNotify(i 0x08000000, i 0, p 0, p 0)'
