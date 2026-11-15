// Vercel Function (Node.js runtime): GET /api/health. All logic lives in lib/server (see router.ts).
import { handle } from '../lib/server/router.js';

export function GET(request: Request): Promise<Response> {
  return handle(request);
}
