import React from 'react';
import { createRoot } from 'react-dom/client';
import { ChatScreen } from '../../src/screens/Chat';
import { newSession, selectSession, useStore } from '../../src/lib/store';

function Probe() {
  const sessions = useStore(s => s.sessions);
  const activeSession = useStore(s => s.activeSession);
  return <>
    <div>
      <button type="button" onClick={() => newSession()}>New test chat</button>
      {sessions.map((chat, i) => (
        <button key={chat.id} type="button" data-session-id={chat.id} onClick={() => selectSession(chat.id)}>
          Open chat {i + 1}
        </button>
      ))}
      <span id="active-session">{activeSession ?? ''}</span>
    </div>
    <ChatScreen />
  </>;
}

createRoot(document.getElementById('root')!).render(<Probe />);
