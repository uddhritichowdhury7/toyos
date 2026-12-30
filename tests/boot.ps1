Remove-Item boot.log -ErrorAction SilentlyContinue
$qemuArgs = "-machine virt -m 128M -display none -monitor none -serial file:boot.log -bios default -kernel kernel.elf"
$p = Start-Process qemu-system-riscv64 -ArgumentList $qemuArgs -PassThru -NoNewWindow
Start-Sleep -Seconds 5
Stop-Process -Id $p.Id -ErrorAction SilentlyContinue
$p.WaitForExit()
$out = Get-Content boot.log -Raw
if ($out -match "tick 3" -and $out -match "hello from user mode" -and $out -match "user program killed") { Write-Host "PASS" }
else { Write-Host "FAIL"; Write-Host $out; exit 1 }
