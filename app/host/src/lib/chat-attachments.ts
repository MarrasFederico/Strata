import { useSyncExternalStore } from 'react';

export interface ComposerAttachment {
  id: string;
  name: string;
  kind: 'text' | 'pdf';
  content?: string;
}

// Keep unsent files in this window only, separate from saved text drafts.
const queues = new Map<string, ComposerAttachment[]>();
const listeners = new Set<() => void>();
const empty: ComposerAttachment[] = [];
const key = (id?: string | null) => id ?? 'new';
const notify = () => { for (const fn of listeners) fn(); };

export function useChatAttachments(id?: string | null): ComposerAttachment[] {
  return useSyncExternalStore(
    fn => { listeners.add(fn); return () => { listeners.delete(fn); }; },
    () => queues.get(key(id)) ?? empty,
  );
}

export function addChatAttachment(id: string | null, item: ComposerAttachment) {
  const k = key(id);
  queues.set(k, [...(queues.get(k) ?? empty), item]);
  notify();
}

export function removeChatAttachments(id: string | null, attachmentIds: string[]) {
  const k = key(id);
  const current = queues.get(k);
  if (!current) return;
  const remove = new Set(attachmentIds);
  if (!remove.size) return;
  const next = current.filter(x => !remove.has(x.id));
  if (next.length === current.length) return;
  if (next.length) queues.set(k, next);
  else queues.delete(k);
  notify();
}

export function dropChatAttachments(id: string) {
  if (queues.delete(key(id))) notify();
}
