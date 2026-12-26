"""Envia o .cia para o 3DS pela rede de casa e mostra o QR code no navegador. Não publica nada na internet."""
import http.server, pathlib, shutil, socket, webbrowser

HERE = pathlib.Path(__file__).resolve().parent
GAME = HERE / 'puzzle-and-bugs.cia'

def address():
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.connect(('8.8.8.8', 80))  # não envia nada, só descobre qual endereço da rede é usado
        return s.getsockname()[0]

state = 'espera'

class Handler(http.server.BaseHTTPRequestHandler):
    def do_GET(self, body=True):
        global state
        if self.path == '/':
            data = (HERE / 'pagina.html').read_text('utf-8').replace('__URL__', URL).encode()
            self.answer('text/html; charset=utf-8', len(data))
            if body: self.wfile.write(data)
        elif self.path == '/estado':
            self.answer('text/plain', len(state))
            if body: self.wfile.write(state.encode())
        elif self.path == '/' + GAME.name:
            self.answer('application/octet-stream', GAME.stat().st_size)
            if body:
                print('O 3DS chegou. Enviando...'); state = 'enviando'
                try:
                    with GAME.open('rb') as f: shutil.copyfileobj(f, self.wfile)
                    print('Enviado.'); state = 'enviado'
                except OSError: print('A conexão caiu no meio do envio. Tente de novo.'); state = 'falhou'
        else: self.send_error(404)
    def do_HEAD(self): self.do_GET(False)
    def answer(self, kind, size):
        self.send_response(200); self.send_header('Content-Type', kind); self.send_header('Content-Length', str(size)); self.send_header('Cache-Control', 'no-store'); self.end_headers()
    def log_message(self, *a): pass

server = http.server.ThreadingHTTPServer(('', 0), Handler)
port = server.server_port
URL = f'http://{address()}:{port}/{GAME.name}'
print('Pronto. Leia no 3DS o QR code que abriu no navegador.')
print(f'Se o navegador não abriu: http://localhost:{port}/')
print('Para encerrar, feche esta janela.', flush=True)
webbrowser.open(f'http://localhost:{port}/')
try: server.serve_forever()
except KeyboardInterrupt: pass
