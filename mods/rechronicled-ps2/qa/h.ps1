Add-Type -AssemblyName System.Windows.Forms,System.Drawing
Add-Type @"
using System;using System.Runtime.InteropServices;
public class W{
[DllImport("user32.dll")]public static extern bool SetForegroundWindow(IntPtr h);
[DllImport("user32.dll")]public static extern IntPtr GetForegroundWindow();[DllImport("user32.dll")]public static extern bool BringWindowToTop(IntPtr h);[DllImport("user32.dll")]public static extern bool ShowWindow(IntPtr h,int c);
[DllImport("user32.dll")]public static extern bool GetWindowRect(IntPtr h,out R r);
[DllImport("user32.dll")]public static extern void keybd_event(byte vk,byte sc,uint f,UIntPtr e);
[DllImport("user32.dll")]public static extern uint MapVirtualKey(uint c,uint t);
public struct R{public int L,T,Rt,B;}
public static void Key(byte vk,int ms){byte sc=(byte)MapVirtualKey(vk,0);uint ext=(vk>=0x25&&vk<=0x28)?1u:0u;keybd_event(vk,sc,ext,UIntPtr.Zero);System.Threading.Thread.Sleep(ms);keybd_event(vk,sc,ext|2,UIntPtr.Zero);}
}
"@
$global:QA='C:\Users\rickf\dcqa'
$global:EXE='D:\Master Media Archive\Games\Emulators\PS2\pcsx2-qt.exe'
function PWin { Get-Process pcsx2-qt -ea 0 | ? { $_.MainWindowHandle -ne 0 } | select -first 1 }
function Focus { $p=PWin; if(!$p){throw "no pcsx2"}; $h=$p.MainWindowHandle; for($i=0;$i -lt 5;$i++){ [W]::keybd_event(0x12,0,0,[UIntPtr]::Zero); [W]::keybd_event(0x12,0,2,[UIntPtr]::Zero); [W]::ShowWindow($h,9)|out-null; [W]::BringWindowToTop($h)|out-null; [W]::SetForegroundWindow($h)|out-null; Start-Sleep -m 300; if([W]::GetForegroundWindow() -eq $h){return} }; throw "focus failed" }
function Shot($n){ $p=PWin; if(!$p){ "no window"; return }; $r=New-Object W+R; [W]::GetWindowRect($p.MainWindowHandle,[ref]$r)|out-null; $w=$r.Rt-$r.L; $h=$r.B-$r.T; $b=New-Object Drawing.Bitmap $w,$h; $g=[Drawing.Graphics]::FromImage($b); $g.CopyFromScreen($r.L,$r.T,0,0,$b.Size); $s=New-Object Drawing.Bitmap $b,([int]($w/3)),([int]($h/3)); $f="$QA\$n.png"; $s.Save($f); "$f $w x $h" }
$global:VK=@{X=0x58;C=0x43;Z=0x5A;S=0x53;Enter=0x0D;Back=0x08;Up=0x26;Down=0x28;Left=0x25;Right=0x27;W=0x57;A=0x41;K=0x4B;D=0x44;Q=0x51;E=0x45;F1=0x70;F2=0x71;F3=0x72;Esc=0x1B;Space=0x20}
function Press($k,$ms=120,$after=600){ Focus; [W]::Key([byte]$VK[$k],$ms); Start-Sleep -m $after }

