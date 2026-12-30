# Boots twice on a scratch disk, typing shell commands over a TCP serial port.
[IO.File]::WriteAllBytes("$PWD\test.img", (New-Object byte[] 1048576))

function Run-Boot($commands) {
  $qemuArgs = "-machine virt -m 128M -display none -monitor none -serial tcp:127.0.0.1:4555,server=on,wait=on -bios default -kernel kernel.elf -global virtio-mmio.force-legacy=false -drive file=test.img,if=none,format=raw,id=hd0 -device virtio-blk-device,drive=hd0,bus=virtio-mmio-bus.0"
  $p = Start-Process qemu-system-riscv64 -ArgumentList $qemuArgs -PassThru -NoNewWindow
  $out = New-Object Text.StringBuilder
  try {
    Start-Sleep -Seconds 1
    $client = New-Object System.Net.Sockets.TcpClient("127.0.0.1", 4555)
    $stream = $client.GetStream()
    $buf = New-Object byte[] 4096
    foreach ($cmd in @("") + $commands) {
      if ($cmd) {
        foreach ($ch in "$cmd`r".ToCharArray()) {
          $stream.WriteByte([byte]$ch); Start-Sleep -Milliseconds 30
        }
      }
      $wait = if ($cmd) { 1 } else { 3 }
      $end = (Get-Date).AddSeconds($wait)
      while ((Get-Date) -lt $end) {
        if ($stream.DataAvailable) {
          $n = $stream.Read($buf, 0, $buf.Length)
          [void]$out.Append([Text.Encoding]::ASCII.GetString($buf, 0, $n))
        } else { Start-Sleep -Milliseconds 50 }
      }
    }
    $client.Close()
  } finally {
    Stop-Process -Id $p.Id -ErrorAction SilentlyContinue
    $p.WaitForExit()
  }
  $out.ToString()
}

$first = Run-Boot @("hello", "forktest", "spy", "cowtest", "write note saved-on-disk")
$second = Run-Boot @("cat note")
$ok = $first.Contains("hello from user mode") -and $first.Contains("memory is private") `
  -and $first.Contains("killed") -and $first.Contains("cowtest passed") -and $second.Contains("saved-on-disk")
if ($ok) { Write-Host "PASS" } else { Write-Host "FAIL"; Write-Host $first; Write-Host $second; exit 1 }
