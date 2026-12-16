param($iso)
. C:\Users\rickf\dcqa\h.ps1
Get-Process pcsx2-qt -ea 0 | Stop-Process; Start-Sleep 2
Start-Process $EXE -ArgumentList "-batch","--","`"$iso`""; Start-Sleep 6
$crc=(gc "$env:USERPROFILE\Documents\PCSX2\logs\emulog.txt" | sls 'CRC: (\w+)').Matches[0].Groups[1].Value
Get-Process pcsx2-qt | Stop-Process; Start-Sleep 2
$g="$env:USERPROFILE\Documents\PCSX2\gamesettings\SCUS-97213_$crc.ini"
if(Test-Path $g){ if(!(Test-Path "C:\Users\rickf\dcqa\bak\SCUS-97213_$crc.ini")){Copy-Item $g C:\Users\rickf\dcqa\bak\} ; if(-not (sls -Path $g -Pattern 'InputProfileName = dcqa' -Quiet)){Add-Content $g "`r`n[EmuCore]`r`nInputProfileName = dcqa`r`n[MemoryCards]`r`nSlot1_Enable = true`r`nSlot1_Filename = Mcd_dcqa_DC2.ps2"} } else { Copy-Item "$env:USERPROFILE\Documents\PCSX2\gamesettings\SCUS-97213_C8A40545.ini" $g; "NEW $g" | Add-Content C:\Users\rickf\dcqa\created_inis.txt }
"crc $crc"
Start-Process $EXE -ArgumentList "-batch","--","`"$iso`""; Start-Sleep 30
