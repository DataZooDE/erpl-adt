// Entry of `catalog webui`: the page's <erpl-app-shell> talks to the server that served it.
import { ErplAppShell } from './components/shell';
import { HttpTransport } from './transport/http';

const shell = document.querySelector('erpl-app-shell');
if (shell instanceof ErplAppShell) shell.transport = new HttpTransport();
