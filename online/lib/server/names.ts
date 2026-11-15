/**
 * Names (players and rooms). No free text anywhere online (docs/101 sec. 6.5): names use only what the
 * game's ROM font and name entry can show - A-Z, 0-9, space and . - ! ? - and pass a small blocklist.
 * Lower case input is upper-cased (the game has no lower case); anything else is rejected, not stripped,
 * so what the player typed is what everyone sees.
 */
import { bad } from './http.js';

export const NAME_CHARSET = /^[A-Z0-9 .\-!?]+$/;
/** what a client may send: the same set with lower case (checked BEFORE upper-casing: JavaScript's toUpperCase
 * turns some non-ASCII letters into ASCII ones, e.g. 'ß' -> 'SS', 'ı' -> 'I', 'ﬀ' -> 'FF') */
const INPUT_CHARSET = /^[A-Za-z0-9 .\-!?]+$/;
export const PLAYER_NAME_MAX = 12;
export const ROOM_NAME_MAX = 20;

/**
 * Deliberately short: common English profanity and slurs, matched as substrings after removing spaces /
 * symbols and undoing digit-for-letter swaps. It catches the obvious cases; the presets on the NAME screen
 * remain the default. Extend as needed.
 */
// Words that are substrings of ordinary names (GRAPE, COCKPIT, SPICY, DICKENS) are left out on purpose.
const BLOCKLIST = [
  'FUCK',
  'SHIT',
  'CUNT',
  'BITCH',
  'WHORE',
  'SLUT',
  'PUSSY',
  'ASSHOLE',
  'BASTARD',
  'NIGGER',
  'NIGGA',
  'FAGGOT',
  'KIKE',
  'CHINK',
  'RETARD',
  'TRANNY',
  'NAZI',
  'HITLER',
  'PORN',
];

const LEET: Record<string, string> = {
  '0': 'O',
  '1': 'I',
  '3': 'E',
  '4': 'A',
  '5': 'S',
  '7': 'T',
  '8': 'B',
  '9': 'G',
};

export function isBlocked(name: string): boolean {
  const squashed = name.replace(/[^A-Z0-9]/g, '');
  const unleet = squashed.replace(/[0-9]/g, (d) => LEET[d] ?? d);
  return BLOCKLIST.some((w) => squashed.includes(w) || unleet.includes(w));
}

/** Validate and normalise a name; throws a 400 with a specific code. */
export function cleanName(raw: unknown, max: number, what = 'name'): string {
  if (typeof raw !== 'string') throw bad(`${what}_required`, `${what} must be a string`);
  // ASCII only, checked on the raw input: no NUL / control characters / newlines / emoji / look-alikes, and the
  // length below counts exactly the characters everyone will see
  if (raw.length < 1 || raw.length > max) throw bad(`${what}_length`, `${what} must be 1-${max} characters`);
  if (!INPUT_CHARSET.test(raw)) throw bad(`${what}_charset`, `${what} may only use A-Z 0-9 space . - ! ?`);
  const n = raw.toUpperCase();
  if (!NAME_CHARSET.test(n)) throw bad(`${what}_charset`, `${what} may only use A-Z 0-9 space . - ! ?`);
  if (n !== n.trim() || n.includes('  '))
    throw bad(`${what}_spaces`, `${what} may not start or end with a space or contain double spaces`);
  if (!/[A-Z0-9]/.test(n)) throw bad(`${what}_charset`, `${what} needs a letter or digit`);
  if (isBlocked(n)) throw bad(`${what}_blocked`, `${what} is not allowed`);
  return n;
}
