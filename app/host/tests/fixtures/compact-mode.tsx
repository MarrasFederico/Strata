import React from 'react';
import { createRoot } from 'react-dom/client';
import { ChatScreen } from '../../src/screens/Chat';
import { newSession } from '../../src/lib/store';

newSession();
createRoot(document.getElementById('root')!).render(<ChatScreen />);
