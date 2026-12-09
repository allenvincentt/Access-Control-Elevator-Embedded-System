import { useEffect } from 'react';

import { announceStepOut } from '@/lib/speech';

const REPEAT_MS = 8000;

export function useStepOutNarration(active: boolean) {
  useEffect(() => {
    if (!active) return;
    announceStepOut();
    const timer = setInterval(announceStepOut, REPEAT_MS);
    return () => clearInterval(timer);
  }, [active]);
}

export default useStepOutNarration;
