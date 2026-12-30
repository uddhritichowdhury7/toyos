# Boots the kernel, types shell commands over a local TCP serial port, checks output.
$qemuArgs = "-machine virt -m 128M -display none -monitor none -serial tcp:127.0.0.1:4555,server=on,wait=on -bios default -kernel kernel.elf"
$p = Start-Process qemu-system-riscv64 -ArgumentList $qemuArgs -PassThru -NoNewWindow
$script:out = ""
try {
  Start-Sleep -Seconds 1
  $client = New-Object System.Net.Sockets.TcpClient("127.0.0.1", 4555)
  $stream = $client.GetStream()
  function Read-For($seconds) {
    $buf = New-Object byte[] 4096
    $end = (Get-Date).AddSeconds($seconds)
    while ((Get-Date) -lt $end) {
      if ($stream.DataAvailable) {
        $n = $stream.Read($buf, 0, $buf.Length)
        $script:out += [Text.Encoding]::ASCII.GetString($buf, 0, $n)
      } else { Start-Sleep -Milliseconds 50 }
    }
  }
  Read-For 3
  foreach ($cmd in "hello", "forktest", "spy", "hello") {
    foreach ($ch in "$cmd`r".ToCharArray()) {
      $stream.WriteByte([byte]$ch); Start-Sleep -Milliseconds 30
    }
    Read-For 1
  }
  $client.Close()
} finally {
  Stop-Process -Id $p.Id -ErrorAction SilentlyContinue
}
$ok = $true
foreach ($want in "hello from user mode", "memory is private", "killed") {
  if (-not $script:out.Contains($want)) { $ok = $false }
}
if ($ok -and -not $script:out.Contains("FAIL")) { Write-Host "PASS" }
else { Write-Host "FAIL"; Write-Host $script:out; exit 1 }
