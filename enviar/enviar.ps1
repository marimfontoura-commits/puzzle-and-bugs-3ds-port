# Envia o .cia para o 3DS pela rede de casa e mostra o QR code no navegador. Não publica nada na internet.
# Roda como administrador para abrir uma porta no firewall, só para a rede local, e a fecha ao terminar.
$ErrorActionPreference = 'Stop'
$name = 'puzzle-and-bugs.cia'
$rule = 'Puzzle and Bugs: enviar para o 3DS'
$game = Join-Path $PSScriptRoot $name
if (-not (Test-Path -LiteralPath $game)) { Write-Host 'Faltou o jogo. Extraia o zip inteiro para uma pasta e abra de novo.'; return }

function Close-Port { Remove-NetFirewallRule -DisplayName $rule -ErrorAction SilentlyContinue }

$probe = New-Object Net.Sockets.Socket([Net.Sockets.AddressFamily]::InterNetwork, [Net.Sockets.SocketType]::Dgram, [Net.Sockets.ProtocolType]::Udp)
$probe.Connect('8.8.8.8', 80)  # não envia nada, só descobre qual endereço da rede é usado
$ip = $probe.LocalEndPoint.Address.ToString()
$probe.Dispose()

# O HttpListener atende pelo próprio Windows, então um bloqueio antigo ao PowerShell no firewall não atrapalha.
$server = $null
foreach ($port in 8973..8982) {
  $server = New-Object Net.HttpListener
  $server.Prefixes.Add("http://+:$port/")
  try { $server.Start(); break } catch { $server = $null }
}
if (-not $server) { Write-Host 'Não consegui abrir o envio. Abra de novo e responda Sim quando o Windows pedir permissão.'; return }

try {
  Close-Port
  New-NetFirewallRule -DisplayName $rule -Direction Inbound -Action Allow -Protocol TCP -LocalPort $port -RemoteAddress LocalSubnet -Profile Any | Out-Null

  $url = "http://${ip}:$port/$name"
  $html = [IO.File]::ReadAllText((Join-Path $PSScriptRoot 'pagina.html'), [Text.Encoding]::UTF8).Replace('__URL__', $url)
  $page = [Text.Encoding]::UTF8.GetBytes($html)
  $state = 'espera'

  Write-Host 'Pronto. Leia no 3DS o QR code que abriu no navegador.'
  Write-Host "Se o navegador não abriu: http://localhost:$port/"
  Write-Host 'Quando terminar, aperte Enter aqui para encerrar.'
  try { Start-Process explorer.exe "http://localhost:$port/" } catch { }

  $next = $server.GetContextAsync()
  while ($true) {
    if (-not $next.Wait(300)) {
      if (-not [Console]::IsInputRedirected -and [Console]::KeyAvailable -and [Console]::ReadKey($true).Key -eq 'Enter') { break }
      continue
    }
    $context = $next.Result; $next = $server.GetContextAsync()
    $path = $context.Request.Url.AbsolutePath; $answer = $context.Response
    $body = $null; $sending = $false
    try {
      if ($path -eq '/') { $body = New-Object IO.MemoryStream(, $page); $answer.ContentType = 'text/html; charset=utf-8' }
      elseif ($path -eq '/estado') { $body = New-Object IO.MemoryStream(, [Text.Encoding]::ASCII.GetBytes($state)); $answer.ContentType = 'text/plain'; $answer.Headers.Add('Cache-Control', 'no-store') }
      elseif ($path -eq "/$name") { $body = [IO.File]::OpenRead($game); $answer.ContentType = 'application/octet-stream'; $sending = $context.Request.HttpMethod -eq 'GET' }
      else { $body = New-Object IO.MemoryStream; $answer.StatusCode = 404 }
      $answer.ContentLength64 = $body.Length
      if ($sending) { Write-Host 'O 3DS chegou. Enviando...'; $state = 'falhou' }
      if ($context.Request.HttpMethod -ne 'HEAD') { $body.CopyTo($answer.OutputStream) }
      $answer.Close()
      if ($sending) { Write-Host 'Enviado.'; $state = 'enviado' }
    } catch {
      if ($sending) { Write-Host 'A conexão caiu no meio do envio. Tente de novo.' }
      $answer.Abort()
    } finally { if ($body) { $body.Dispose() } }
  }
} finally { $server.Close(); Close-Port }
