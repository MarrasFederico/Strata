import type { ChatMessage } from './types';

/** Without a trusted boundary, prefer the existing file preview to exposing file contents. */
export function visiblePrompt(m: Pick<ChatMessage, 'content' | 'promptOffset' | 'attachments'>, reply?: string) {
  if (!m.attachments?.length) return reply ?? m.content;
  const start = m.promptOffset;
  if (start === undefined || !Number.isSafeInteger(start) || start <= 0 || start > m.content.length ||
      m.attachments.some(a => a.end !== undefined && a.end > start)) return '';
  return m.content.slice(start);
}

// The end-of-turn sweep can append file receipts after the answer, without any further tool calls.
export function finalTextBlockIndex(blocks: NonNullable<ChatMessage['blocks']>) {
  for (let i = blocks.length - 1; i >= 0; i--) {
    const block = blocks[i];
    if (block.kind === 'text') return i;
    if (!block.closed || block.line || !block.files?.length) break;
  }
  return -1;
}

export function visibleAnswer(m: Pick<ChatMessage, 'content' | 'blocks' | 'finalTextAt'>) {
  if (m.finalTextAt && m.finalTextAt > 0 && m.content.slice(m.finalTextAt).trim()) return m.content.slice(m.finalTextAt);
  const last = m.blocks?.some(b => b.kind === 'group') ? m.blocks[finalTextBlockIndex(m.blocks)] : undefined;
  if (last?.kind === 'text' && last.text.trim()) return last.text;
  return m.content;
}
