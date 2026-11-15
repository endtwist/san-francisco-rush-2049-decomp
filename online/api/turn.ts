// Vercel Function (Node.js runtime): POST /api/turn (short-lived Cloudflare TURN credentials). Logic: lib/server/turn.ts.
import { handle } from '../lib/server/router.js';

export function POST(request: Request): Promise<Response> {
  return handle(request);
}
export function OPTIONS(request: Request): Promise<Response> {
  return handle(request);
}
