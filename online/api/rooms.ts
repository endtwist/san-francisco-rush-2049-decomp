// Vercel Function (Node.js runtime): /api/rooms and every /api/rooms/:id/:action (rewritten here by
// vercel.json as /api/rooms?_id=:id&_action=:action). Logic: lib/server (router.ts, rooms.ts).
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
