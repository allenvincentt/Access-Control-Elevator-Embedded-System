import { Animated, Platform, type ViewStyle } from 'react-native';

import { GlassMotion } from '@/constants/glassTheme';

export type TweenValue = Animated.AnimatedInterpolation<number>;

const COLLAPSE_VAR = '--sidebar-collapse';
const isWeb = Platform.OS === 'web';

type PropertyRegistry = {
  registerProperty?: (definition: {
    name: string;
    syntax: string;
    inherits: boolean;
    initialValue: string;
  }) => void;
};

if (isWeb) {
  try {
    (globalThis as { CSS?: PropertyRegistry }).CSS?.registerProperty?.({
      name: COLLAPSE_VAR,
      syntax: '<number>',
      inherits: true,
      initialValue: '0',
    });
  } catch {}
}

export const usesCssTween = isWeb;

export function collapseRootStyle(collapsed: boolean): ViewStyle | null {
  if (!isWeb) return null;
  return {
    [COLLAPSE_VAR]: collapsed ? '1' : '0',
    transitionProperty: COLLAPSE_VAR,
    transitionDuration: `${GlassMotion.morph.duration}ms`,
    transitionTimingFunction: 'cubic-bezier(0.33, 1, 0.68, 1)',
  } as unknown as ViewStyle;
}

export function collapseTween(
  progress: Animated.Value,
  expanded: number,
  collapsed: number,
  unit: 'px' | '' = 'px',
): TweenValue {
  if (!isWeb) {
    return progress.interpolate({ inputRange: [0, 1], outputRange: [expanded, collapsed] });
  }
  return `calc(${expanded}${unit} + var(${COLLAPSE_VAR}) * ${collapsed - expanded}${unit})` as unknown as TweenValue;
}

export function collapseFade(progress: Animated.Value, hiddenAt: number): TweenValue {
  if (!isWeb) {
    return progress.interpolate({ inputRange: [0, hiddenAt, 1], outputRange: [1, 0, 0] });
  }
  return `max(0, 1 - var(${COLLAPSE_VAR}) / ${hiddenAt})` as unknown as TweenValue;
}
