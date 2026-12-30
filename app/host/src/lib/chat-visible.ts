import { sayLines } from './app-lines';
import type { ChatMessage } from './types';

/** Without a trusted boundary, prefer the existing file preview to exposing file contents. */
export function visiblePrompt(m: Pick<ChatMessage, 'content' | 'promptOffset' | 'attachments'>, reply?: string) {
  if (!m.attachments?.length) return reply ?? m.content;
  const start = m.promptOffset;
  if (start === undefined || !Number.isSafeInteger(start) || start <= 0 || start > m.content.length ||
      m.attachments.some(a => a.end !== undefined && a.end > start)) return '';
  return m.content.slice(start);
}

/** The text blocks of a reply that stand below its steps card: the last one, and in a finished reply also the last text of the model, when more tool use or only a notice of the app came after it. */
export function answerBlocks(m: Pick<ChatMessage, 'blocks' | 'appLines' | 'streaming'>): number[] {
  const blocks = m.blocks ?? [], end = blocks.length - 1;
  const last = blocks[end]?.kind === 'text' ? [end] : [];
  if (m.streaming) return last;
  const wrote = (text: string) => {
    for (const line of m.appLines ?? []) for (const words of [line.text, sayLines(line.text, [line])]) if (words) text = text.replace(words, () => '');
    return /[\p{L}\p{N}]/u.test(text);
  };
  const at = blocks.findLastIndex(b => b.kind === 'text' && wrote(b.text));
  return at < 0 || at === end ? last : [at, ...last];
}

export function visibleAnswer(m: Pick<ChatMessage, 'content' | 'blocks' | 'finalTextAt' | 'appLines'>) {
  if (m.finalTextAt && m.finalTextAt > 0 && m.content.slice(m.finalTextAt).trim()) return m.content.slice(m.finalTextAt);
  if (m.blocks?.some(b => b.kind === 'group')) {
    const text = answerBlocks(m).map(i => m.blocks![i]).flatMap(b => b.kind === 'text' && b.text.trim() ? [b.text] : []).join('\n\n');
    if (text) return text;
  }
  return m.content;
}
