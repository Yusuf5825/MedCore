import sys
import webbrowser
from werkzeug.serving import make_server
from python_engine.portal import create_app

if __name__ == '__main__':
    app = create_app()
    app.config['DEMO'] = '--demo' in sys.argv
    # Bind first. Only open the browser once this exact instance owns its port.
    host = '127.0.0.1'
    try:
        server = make_server(host, 5000, app, threaded=True)
    except (OSError, SystemExit):
        server = make_server(host, 0, app, threaded=True)
    port = server.server_port
    url = f'http://{host}:{port}/'
    app.config['SESSION_COOKIE_NAME'] = f'medcore_v8_{port}'
    print('MedCore V8', url, flush=True)
    print('Yonetici: storage/yonetici.txt   Doktor: storage/doktorlar.txt', flush=True)
    if '--open' in sys.argv:
        webbrowser.open(url)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass
    finally:
        server.server_close()
