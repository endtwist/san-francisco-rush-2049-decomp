/** A tiny API client for tests: in-process (router.handle) or over HTTP (dev server). */
import type { Ctx } from '../../lib/server/context.js';
import { handle } from '../../lib/server/router.js';

export type Transport = (req: Request) => Promise<Response>;

export const inProcess =
  (ctx: Ctx): Transport =>
  (req) =>
    handle(req, ctx);
export const overHttp = (): Transport => (req) => fetch(req);

export interface Reply<T = any> {
  status: number;
  body: T;
  headers: Headers;
}

export class Player {
  token = '';
  playerId = '';
  constructor(
    readonly name: string,
    private base: string,
    private t: Transport,
    readonly ip: string,
  ) {}

  async call<T = any>(method: string, path: string, body?: unknown, auth = true): Promise<Reply<T>> {
    const headers: Record<string, string> = { 'x-forwarded-for': this.ip };
    if (auth && this.token) headers.authorization = `Bearer ${this.token}`;
    if (body !== undefined) headers['content-type'] = 'application/json';
    const res = await this.t(
      new Request(this.base + path, {
        method,
        headers,
        body: body === undefined ? undefined : JSON.stringify(body),
      }),
    );
    const text = await res.text();
    return { status: res.status, body: text ? JSON.parse(text) : null, headers: res.headers };
  }

  async login(extra: Record<string, unknown> = {}): Promise<this> {
    const r = await this.call('POST', '/api/session', { name: this.name, ...extra }, false);
    if (r.status !== 201) throw new Error(`login ${this.name}: ${r.status} ${JSON.stringify(r.body)}`);
    this.token = r.body.token;
    this.playerId = r.body.playerId;
    return this;
  }

  /** call() that throws unless the status is as expected; returns the body. */
  async ok<T = any>(method: string, path: string, body?: unknown, expect = [200, 201]): Promise<T> {
    const r = await this.call<T>(method, path, body);
    if (!expect.includes(r.status))
      throw new Error(`${this.name} ${method} ${path}: ${r.status} ${JSON.stringify(r.body)}`);
    return r.body;
  }
}
