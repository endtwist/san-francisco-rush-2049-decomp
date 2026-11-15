// Vercel Function (Node.js runtime): /api/signal (WebRTC offer / answer / ICE mailbox). Logic: lib/server/signal.ts.
import { handle } from '../lib/server/router.js';

export function GET(request: Request): Promise<Response> {
  return handle(request);
}
export function POST(request: Request): Promise<Response> {
  return handle(request);
}
export function OPTIONS(request: Request): Promise<Response> {
  return handle(request);
}
