import {
  createContext,
  useCallback,
  useContext,
  useEffect,
  useMemo,
  useRef,
  useState,
  type ReactNode,
} from 'react';
import { Platform } from 'react-native';
import type { Session } from '@supabase/supabase-js';

import { useSnackbar } from '@/components/common/Snackbar';
import { AppError, errorMessage, toAppError } from '@/lib/errors';
import { supabase } from '@/lib/supabase';
import {
  fetchProfile,
  signInWithPassword,
  signOutEverywhere,
  updateOwnDisplayName,
} from '@/services/authService';
import type { ProfileRow } from '@/types/database';

export type AuthStatus = 'restoring' | 'signedOut' | 'signedIn';

type AuthContextValue = {
  status: AuthStatus;
  session: Session | null;
  profile: ProfileRow | null;
  isAuthenticated: boolean;
  isRestoring: boolean;
  isAdmin: boolean;
  signIn: (email: string, password: string) => Promise<void>;
  signOut: () => Promise<void>;
  refreshProfile: () => Promise<void>;
  updateDisplayName: (fullName: string) => Promise<void>;
};

const DEFINITIVE_PROFILE_ERRORS = new Set(['NOT_FOUND', 'FORBIDDEN', 'NOT_AUTHORIZED']);

const AuthContext = createContext<AuthContextValue | null>(null);

export function AuthProvider({ children }: { children: ReactNode }) {
  const [status, setStatus] = useState<AuthStatus>(
    Platform.OS === 'web' ? 'restoring' : 'signedOut',
  );
  const [session, setSession] = useState<Session | null>(null);
  const [profile, setProfile] = useState<ProfileRow | null>(null);
  const snackbar = useSnackbar();
  const mounted = useRef(true);
  const signingIn = useRef(false);
  const resolveId = useRef(0);
  const activeUserId = useRef<string | null>(null);

  useEffect(() => {
    mounted.current = true;
    return () => {
      mounted.current = false;
    };
  }, []);

  const clearSession = useCallback(() => {
    activeUserId.current = null;
    if (!mounted.current) return;
    setSession(null);
    setProfile(null);
    setStatus('signedOut');
  }, []);

  const resolveProfile = useCallback(
    async (next: Session | null) => {
      resolveId.current += 1;
      const id = resolveId.current;
      const isStale = () => !mounted.current || resolveId.current !== id;

      if (!next?.user?.id) {
        clearSession();
        return;
      }

      try {
        const row = await fetchProfile(next.user.id);
        if (isStale()) return;

        if (!row.is_active) {
          throw new AppError(
            'FORBIDDEN',
            'This account has been deactivated. Contact an administrator.',
          );
        }

        activeUserId.current = next.user.id;
        setSession(next);
        setProfile(row);
        setStatus('signedIn');
      } catch (caught) {
        if (isStale()) return;
        const failure = toAppError(caught, 'Your profile could not be loaded. Sign in again.');

        if (
          activeUserId.current === next.user.id &&
          !DEFINITIVE_PROFILE_ERRORS.has(failure.code)
        ) {
          setSession(next);
          return;
        }

        clearSession();
        await supabase.auth.signOut({ scope: 'local' }).catch(() => undefined);
        throw failure;
      }
    },
    [clearSession],
  );

  useEffect(() => {
    let cancelled = false;

    const { data: subscription } = supabase.auth.onAuthStateChange((event) => {
      if (signingIn.current) return;
      setTimeout(async () => {
        if (cancelled || signingIn.current) return;
        try {
          const { data } = await supabase.auth.getSession();
          if (cancelled || signingIn.current) return;
          const current = data.session;
          if (
            current &&
            current.user.id === activeUserId.current &&
            (event === 'TOKEN_REFRESHED' || event === 'USER_UPDATED')
          ) {
            setSession(current);
            return;
          }
          await resolveProfile(current);
        } catch (caught) {
          if (cancelled) return;
          if (!activeUserId.current) clearSession();
          snackbar.show(errorMessage(caught), { variant: 'error' });
        }
      }, 0);
    });

    return () => {
      cancelled = true;
      subscription.subscription.unsubscribe();
    };
  }, [clearSession, resolveProfile, snackbar]);

  const signIn = useCallback(
    async (email: string, password: string) => {
      signingIn.current = true;
      try {
        const next = await signInWithPassword(email, password);
        await resolveProfile(next);
      } catch (error) {
        clearSession();
        throw error;
      } finally {
        signingIn.current = false;
      }
    },
    [clearSession, resolveProfile],
  );

  const signOut = useCallback(async () => {
    resolveId.current += 1;
    try {
      await signOutEverywhere();
    } finally {
      clearSession();
    }
  }, [clearSession]);

  const refreshProfile = useCallback(async () => {
    if (!session?.user?.id) return;
    try {
      const row = await fetchProfile(session.user.id);
      if (mounted.current) setProfile(row);
    } catch {
      return;
    }
  }, [session]);

  const updateDisplayName = useCallback(
    async (fullName: string) => {
      if (!session?.user?.id) return;
      const row = await updateOwnDisplayName(session.user.id, fullName);
      if (mounted.current) setProfile(row);
    },
    [session],
  );

  const value = useMemo<AuthContextValue>(
    () => ({
      status,
      session,
      profile,
      isRestoring: status === 'restoring',
      isAuthenticated: status === 'signedIn' && profile != null,
      isAdmin: profile?.user_role === 'Admin',
      signIn,
      signOut,
      refreshProfile,
      updateDisplayName,
    }),
    [status, session, profile, signIn, signOut, refreshProfile, updateDisplayName],
  );

  return <AuthContext.Provider value={value}>{children}</AuthContext.Provider>;
}

export function useAuth(): AuthContextValue {
  const value = useContext(AuthContext);
  if (!value) {
    throw new Error('useAuth must be used inside <AuthProvider>.');
  }
  return value;
}

export { errorMessage };
