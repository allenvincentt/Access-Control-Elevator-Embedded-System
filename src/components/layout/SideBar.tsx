import { useCallback, useEffect, useLayoutEffect, useRef, useState, type ReactNode } from 'react';
import {
  Animated,
  Pressable,
  ScrollView,
  StyleSheet,
  Text,
  useWindowDimensions,
  View,
  type LayoutChangeEvent,
  type ViewStyle,
} from 'react-native';
import { useSafeAreaInsets } from 'react-native-safe-area-context';

import {
  GlassLensView,
  GlassPanel,
  useAnimatedValue,
  useGlassInteraction,
  useGlassLens,
  type GlassLensTarget,
} from '@/components/GlassPanel';
import { BubbleButton, BubbleButtonGhostMetrics } from '@/components/ui/buttons/BubbleButton';
import { Icon } from '@/components/ui/Icon';
import { MonjiMark, MONJI_MARK_RATIO } from '@/components/ui/MonjiMark';
import {
  adminNavFlat,
  adminNavigation,
  type AdminNavItem,
  type AdminSection,
} from '@/constants/adminNav';
import { APP_NAME } from '@/constants/app';
import {
  collapseFade,
  collapseRootStyle,
  collapseTween,
  usesCssTween,
} from '@/components/layout/sidebarTween';
import { GlassMotion } from '@/constants/glassTheme';
import { colors, fontFamily, layout, radius } from '@/constants/themeColor';

type ItemLocalLayout = { x: number; y: number; width: number; height: number };

export const SIDEBAR_WIDTH_EXPANDED = 248;
export const SIDEBAR_WIDTH_COLLAPSED = 84;
export const SIDEBAR_MARGIN = 16;

const SHELL_PADDING_EXPANDED = 14;
const SHELL_PADDING_COLLAPSED = 10;
const SHELL_PADDING_VERTICAL = 18;
const BRAND_MARK_WIDTH_EXPANDED = 62;
const BRAND_MARK_WIDTH_COLLAPSED = 40;
const BRAND_ROW_HEIGHT = 44;
const BRAND_NAME_WIDTH =
  SIDEBAR_WIDTH_EXPANDED -
  SHELL_PADDING_EXPANDED * 2 -
  BubbleButtonGhostMetrics.paddingHorizontal * 2 -
  BRAND_MARK_WIDTH_EXPANDED -
  BubbleButtonGhostMetrics.gap;

const PILL_RADIUS = 30;
const PILL_PADDING_VERTICAL = 10;
const PILL_GAP = 12;
const GROUP_GAP_EXPANDED = 14;
const GROUP_LABEL_HEIGHT = 20;
const SCROLL_BLEED = 8;

type NavSpot = { expanded: number; collapsed: number };

const NAV_GROUP_TOP: Record<string, NavSpot> = {};
const NAV_ITEM_TOP = {} as Record<AdminSection, NavSpot>;

{
  const row = BubbleButtonGhostMetrics.height + BubbleButtonGhostMetrics.spacing;
  const top: NavSpot = { expanded: 0, collapsed: 0 };
  for (const group of adminNavigation) {
    NAV_GROUP_TOP[group.label] = { ...top };
    group.items.forEach((item, index) => {
      NAV_ITEM_TOP[item.section] = {
        expanded: top.expanded + GROUP_LABEL_HEIGHT + index * row,
        collapsed: top.collapsed + PILL_PADDING_VERTICAL + index * row,
      };
    });
    top.expanded += GROUP_LABEL_HEIGHT + group.items.length * row + GROUP_GAP_EXPANDED;
    top.collapsed +=
      PILL_PADDING_VERTICAL * 2 -
      BubbleButtonGhostMetrics.spacing +
      group.items.length * row +
      PILL_GAP;
  }
}

const NAV_ICON_CENTER_SHIFT = Math.max(
  (SIDEBAR_WIDTH_COLLAPSED -
    SHELL_PADDING_COLLAPSED * 2 -
    BubbleButtonGhostMetrics.paddingHorizontal * 2 -
    BubbleButtonGhostMetrics.iconSlot) /
    2,
  0,
);

const TAB_HEIGHT = 44;
const TAB_ICON_SIZE = 19;
const TAB_BADGE_RADIUS = TAB_HEIGHT / 2;
const MOBILE_SHELL_PADDING = 5;
const MOBILE_SHELL_RADIUS = TAB_HEIGHT / 2 + MOBILE_SHELL_PADDING;

const BRAND_SHADOW = {
  shadowColor: colors.primary,
  shadowRadius: 14,
  shadowOffset: { width: 0, height: 6 },
  elevation: 7,
};

const BRAND_SHADOW_COMPACT = {
  shadowColor: colors.primary,
  shadowOpacity: 0.06,
  shadowRadius: 10,
  shadowOffset: { width: 0, height: 3 },
  elevation: 2,
};

type SideBarProps = {
  activeSection: AdminSection;
  onNavigate: (section: AdminSection) => void;
  collapsed: boolean;
  onToggleCollapsed: () => void;
  onSignOut?: () => void;
};

export function SideBar({
  activeSection,
  onNavigate,
  collapsed,
  onToggleCollapsed,
  onSignOut,
}: SideBarProps) {
  const { width } = useWindowDimensions();
  const { top: safeAreaTop, bottom: safeAreaBottom } = useSafeAreaInsets();
  const compact = width < layout.compactNavigation;
  const collapseProgress = useAnimatedValue(collapsed ? 1 : 0);
  const shellInteraction = useGlassInteraction({ shimmerOnPress: false });
  const railInteraction = useGlassInteraction({ shimmerOnPress: false });

  const navLens = useGlassLens('y');
  const previousActiveSection = useRef<AdminSection | null>(null);

  useLayoutEffect(() => {
    const spot = NAV_ITEM_TOP[activeSection];
    const target: GlassLensTarget = {
      x: 0,
      y: collapsed ? spot.collapsed : spot.expanded,
      width: SIDEBAR_WIDTH_EXPANDED - SHELL_PADDING_EXPANDED * 2,
      height: BubbleButtonGhostMetrics.height,
    };

    if (previousActiveSection.current !== activeSection) {
      previousActiveSection.current = activeSection;
      navLens.moveTo(target);
    } else {
      navLens.snapTo(target);
    }
  }, [activeSection, collapsed, navLens]);

  useEffect(() => {
    if (usesCssTween) {
      return;
    }
    Animated.timing(collapseProgress, {
      toValue: collapsed ? 1 : 0,
      duration: GlassMotion.morph.duration,
      easing: GlassMotion.morph.easing,
      useNativeDriver: false,
    }).start();
  }, [collapsed, collapseProgress]);

  const handleToggleCollapsed = useCallback(() => {
    shellInteraction.triggerShimmer();
    onToggleCollapsed();
  }, [onToggleCollapsed, shellInteraction]);

  useEffect(() => {
    if (compact) {
      railInteraction.triggerShimmer();
    }
  }, [activeSection, compact, railInteraction]);

  const mobileLens = useGlassLens('x');
  const [mobileTabLayouts, setMobileTabLayouts] = useState<
    Partial<Record<AdminSection, ItemLocalLayout>>
  >({});
  const previousMobileSection = useRef<AdminSection | null>(null);

  const registerMobileTabLayout = useCallback(
    (section: AdminSection, event: LayoutChangeEvent) => {
      const { x, y, width: itemWidth, height } = event.nativeEvent.layout;
      setMobileTabLayouts((current) => {
        const previous = current[section];
        if (
          previous &&
          previous.x === x &&
          previous.y === y &&
          previous.width === itemWidth &&
          previous.height === height
        ) {
          return current;
        }
        return { ...current, [section]: { x, y, width: itemWidth, height } };
      });
    },
    [],
  );

  useEffect(() => {
    if (!compact) {
      return;
    }
    const layout = mobileTabLayouts[activeSection];
    if (!layout) {
      return;
    }

    const target: GlassLensTarget = {
      x: layout.x,
      y: layout.y,
      width: layout.width,
      height: layout.height,
    };

    if (previousMobileSection.current !== activeSection) {
      previousMobileSection.current = activeSection;
      mobileLens.moveTo(target);
    } else {
      mobileLens.resize(target);
    }
  }, [activeSection, compact, mobileTabLayouts, mobileLens]);

  if (compact) {
    return (
      <GlassPanel
        variant="floating"
        backgroundHint={colors.background}
        reflection
        sheen
        liveBlur
        interaction={railInteraction}
        style={[styles.mobileShell, { bottom: Math.max(safeAreaBottom, 10) + 10 }, BRAND_SHADOW_COMPACT]}>
        <View pointerEvents="none" style={styles.mobileShellEdge} />
        <View style={styles.mobileRow}>
          <GlassLensView
            lens={mobileLens}
            radius={TAB_BADGE_RADIUS}
            variant="chip"
            tint={colors.primaryTint}
            backgroundHint={colors.background}
            blurEnabled={false}
          />
          {adminNavFlat.map((item) => (
            <MobileNavTab
              key={item.section}
              item={item}
              active={activeSection === item.section}
              onPress={() => onNavigate(item.section)}
              onLayout={(event) => registerMobileTabLayout(item.section, event)}
            />
          ))}
        </View>
      </GlassPanel>
    );
  }

  const tween = (expanded: number, shrunk: number, unit: 'px' | '' = 'px') =>
    collapseTween(collapseProgress, expanded, shrunk, unit);

  const panelWidth = tween(SIDEBAR_WIDTH_EXPANDED, SIDEBAR_WIDTH_COLLAPSED);
  const navItemWidth = tween(
    SIDEBAR_WIDTH_EXPANDED - SHELL_PADDING_EXPANDED * 2,
    SIDEBAR_WIDTH_COLLAPSED - SHELL_PADDING_COLLAPSED * 2,
  );
  const navLensStyle = { width: navItemWidth } as unknown as ViewStyle;
  const segmentPaddingHorizontal = tween(SHELL_PADDING_EXPANDED, SHELL_PADDING_COLLAPSED);
  const navSpot = NAV_ITEM_TOP[activeSection];
  const navLensBase = collapsed ? navSpot.collapsed : navSpot.expanded;
  const navLensOrigin = (group?: NavSpot) => ({
    left: segmentPaddingHorizontal,
    top: tween(
      navSpot.expanded - navLensBase - (group?.expanded ?? 0),
      navSpot.collapsed - navLensBase - (group?.collapsed ?? 0),
    ),
  });
  const labelOpacity = collapseFade(collapseProgress, 0.6);
  const groupLabelHeight = tween(GROUP_LABEL_HEIGHT, 0);
  const iconShift = tween(0, NAV_ICON_CENTER_SHIFT);
  const shellRadius = tween(32, 40);
  const shellPresence = tween(1, 0, '');
  const pillPresence = tween(0, 1, '');
  const segmentPaddingVertical = tween(0, PILL_PADDING_VERTICAL);
  const shellPaddingVertical = tween(SHELL_PADDING_VERTICAL, 0);
  const railGap = tween(4, PILL_GAP);
  const groupGap = tween(GROUP_GAP_EXPANDED, PILL_GAP);
  const brandMarkWidth = tween(BRAND_MARK_WIDTH_EXPANDED, BRAND_MARK_WIDTH_COLLAPSED);
  const brandMarkHeight = tween(
    BRAND_MARK_WIDTH_EXPANDED * MONJI_MARK_RATIO,
    BRAND_MARK_WIDTH_COLLAPSED * MONJI_MARK_RATIO,
  );
  const brandPaddingBottom = tween(16, 0);
  const footerPaddingTop = tween(10, 0);
  const shellShadow = usesCssTween
    ? null
    : [BRAND_SHADOW, { shadowOpacity: tween(0.1, 0) }];

  const segmentStyle = {
    paddingHorizontal: segmentPaddingHorizontal,
    paddingTop: segmentPaddingVertical,
    paddingBottom: tween(0, PILL_PADDING_VERTICAL - BubbleButtonGhostMetrics.spacing),
  };
  const brandSegmentStyle = {
    paddingHorizontal: segmentPaddingHorizontal,
    paddingVertical: segmentPaddingVertical,
  };

  return (
    <Animated.View
      style={[
        styles.desktopRail,
        collapseRootStyle(collapsed),
        {
          marginTop: safeAreaTop + SIDEBAR_MARGIN,
          marginBottom: safeAreaBottom + SIDEBAR_MARGIN,
          marginLeft: SIDEBAR_MARGIN,
          width: panelWidth,
          paddingVertical: shellPaddingVertical,
          gap: railGap,
        },
      ]}>
      <GlassPanel
        variant="floating"
        backgroundHint={colors.background}
        reflection
        sheen
        blurEnabled={!usesCssTween}
        presence={shellPresence}
        interaction={shellInteraction}
        reflectionStyle={styles.shellReflection}
        style={[styles.desktopShell, shellShadow, { borderRadius: shellRadius }]}>
        <Animated.View
          pointerEvents="none"
          style={[styles.desktopShellEdge, { borderRadius: shellRadius, opacity: shellPresence }]}
        />
      </GlassPanel>

      <SegmentPill presence={pillPresence} interaction={shellInteraction} style={brandSegmentStyle}>
        <Animated.View style={[styles.brandRow, { paddingBottom: brandPaddingBottom }]}>
          <View style={styles.brandMark}>
            <Animated.View style={{ width: brandMarkWidth, height: brandMarkHeight }}>
              <MonjiMark />
            </Animated.View>
          </View>
          <Animated.View style={[styles.brandText, { opacity: labelOpacity }]} pointerEvents="none">
            <View style={styles.brandNameSlot}>
              <Text style={styles.brandName} numberOfLines={1}>
                {APP_NAME}
              </Text>
            </View>
          </Animated.View>
        </Animated.View>
      </SegmentPill>

      <ScrollView
        style={styles.nav}
        contentContainerStyle={styles.navContent}
        showsVerticalScrollIndicator={false}>
        <View style={styles.navSpacer} />

        <Animated.View style={[styles.groups, { gap: groupGap }]}>
          <Animated.View
            pointerEvents="none"
            style={[styles.pillLensOrigin, navLensOrigin(), { opacity: shellPresence }]}>
            <GlassLensView
              lens={navLens}
              style={navLensStyle}
              radius={radius.md}
              tint={colors.primaryTint}
              backgroundHint={colors.background}
            />
          </Animated.View>
          {adminNavigation.map((group) => (
            <SegmentPill
              key={group.label}
              presence={pillPresence}
              interaction={shellInteraction}
              style={segmentStyle}>
              <Animated.View
                pointerEvents="none"
                style={[styles.pillLensClip, { opacity: pillPresence }]}>
                <Animated.View
                  style={[styles.pillLensOrigin, navLensOrigin(NAV_GROUP_TOP[group.label])]}>
                  <GlassLensView
                    lens={navLens}
                    style={navLensStyle}
                    radius={radius.md}
                    tint={colors.primaryTint}
                    backgroundHint={colors.background}
                  />
                </Animated.View>
              </Animated.View>
              <Animated.Text
                style={[styles.groupLabel, { opacity: labelOpacity, height: groupLabelHeight }]}
                numberOfLines={1}
                pointerEvents="none">
                {group.label.toUpperCase()}
              </Animated.Text>
              {group.items.map((item) => (
                <BubbleButton
                  key={item.section}
                  variant="ghost"
                  icon={item.icon}
                  label={item.label}
                  active={activeSection === item.section}
                  activeSkin={false}
                  labelOpacity={labelOpacity}
                  iconOffsetX={iconShift}
                  backgroundHint={colors.background}
                  accessibilityLabel={item.label}
                  accessibilityState={{ selected: activeSection === item.section }}
                  style={styles.navItem}
                  onPress={() => onNavigate(item.section)}
                />
              ))}
            </SegmentPill>
          ))}
        </Animated.View>

        <View style={styles.navSpacer} />
      </ScrollView>

      <SegmentPill presence={pillPresence} interaction={shellInteraction} style={segmentStyle}>
        <Animated.View style={[styles.footer, { paddingTop: footerPaddingTop }]}>
          <Animated.View
            pointerEvents="none"
            style={[styles.footerDivider, { opacity: shellPresence }]}
          />
          <BubbleButton
            variant="ghost"
            icon={collapsed ? 'chevronRight' : 'chevronLeft'}
            label="Collapse"
            labelOpacity={labelOpacity}
            iconOffsetX={iconShift}
            backgroundHint={colors.background}
            accessibilityLabel={collapsed ? 'Expand sidebar' : 'Collapse sidebar'}
            accessibilityState={{ expanded: !collapsed }}
            style={styles.navItem}
            onPress={handleToggleCollapsed}
          />
          {onSignOut ? (
            <BubbleButton
              variant="ghost"
              icon="logout"
              label="Sign out"
              labelOpacity={labelOpacity}
              iconOffsetX={iconShift}
              backgroundHint={colors.background}
              accessibilityLabel="Sign out"
              style={styles.navItem}
              onPress={onSignOut}
            />
          ) : null}
        </Animated.View>
      </SegmentPill>
    </Animated.View>
  );
}

function SegmentPill({
  children,
  presence,
  interaction,
  style,
}: {
  children: ReactNode;
  presence: Animated.AnimatedInterpolation<number>;
  interaction: ReturnType<typeof useGlassInteraction>;
  style: object;
}) {
  return (
    <GlassPanel
      variant="floating"
      backgroundHint={colors.background}
      reflection
      blurEnabled={!usesCssTween}
      presence={presence}
      interaction={interaction}
      reflectionStyle={styles.pillReflection}
      style={[styles.pill, style]}>
      <Animated.View pointerEvents="none" style={[styles.pillEdge, { opacity: presence }]} />
      {children}
    </GlassPanel>
  );
}

function MobileNavTab({
  item,
  active,
  onPress,
  onLayout,
}: {
  item: AdminNavItem;
  active: boolean;
  onPress: () => void;
  onLayout: (event: LayoutChangeEvent) => void;
}) {
  const interaction = useGlassInteraction();
  const activeProgress = useAnimatedValue(active ? 1 : 0);

  useEffect(() => {
    Animated.timing(activeProgress, {
      toValue: active ? 1 : 0,
      duration: GlassMotion.morph.duration,
      easing: GlassMotion.morph.easing,
      useNativeDriver: true,
    }).start();
  }, [active, activeProgress]);

  const rest = activeProgress.interpolate({ inputRange: [0, 1], outputRange: [1, 0] });
  const scale = interaction.press.interpolate({ inputRange: [0, 1], outputRange: [1, 0.92] });
  const label = item.shortLabel ?? item.label;

  return (
    <Pressable
      accessibilityRole="tab"
      accessibilityLabel={item.label}
      accessibilityState={{ selected: active }}
      onPress={onPress}
      onLayout={onLayout}
      onHoverIn={interaction.handlers.onHoverIn}
      onHoverOut={interaction.handlers.onHoverOut}
      onPressIn={interaction.handlers.onPressIn}
      onPressOut={interaction.handlers.onPressOut}
      style={styles.mobileTabPress}>
      <Animated.View style={[styles.mobileTab, { transform: [{ scale }] }]}>
        <View style={styles.mobileTabIcon}>
          <Animated.View style={[styles.mobileTabIconLayer, { opacity: rest }]}>
            <Icon name={item.icon} size={TAB_ICON_SIZE} color={colors.textMuted} />
          </Animated.View>
          <Animated.View style={[styles.mobileTabIconLayer, { opacity: activeProgress }]}>
            <Icon name={item.icon} size={TAB_ICON_SIZE} color={colors.primary} />
          </Animated.View>
        </View>

        <View style={styles.mobileTabLabelWrap}>
          <Animated.Text
            style={[styles.mobileTabLabel, { color: colors.textMuted, opacity: rest }]}
            numberOfLines={1}
            maxFontSizeMultiplier={1.1}>
            {label}
          </Animated.Text>
          <Animated.Text
            style={[
              styles.mobileTabLabel,
              styles.mobileTabLabelLayer,
              { color: colors.primary, opacity: activeProgress },
            ]}
            numberOfLines={1}
            maxFontSizeMultiplier={1.1}>
            {label}
          </Animated.Text>
        </View>
      </Animated.View>
    </Pressable>
  );
}

const styles = StyleSheet.create({
  desktopRail: {
    position: 'relative',
  },
  desktopShell: {
    ...StyleSheet.absoluteFill,
  },
  desktopShellEdge: {
    ...StyleSheet.absoluteFill,
    borderWidth: 1.5,
    borderColor: colors.borderStrong,
  },
  shellReflection: {
    left: 30,
    right: 30,
  },
  pill: {
    borderRadius: PILL_RADIUS,
  },
  pillEdge: {
    ...StyleSheet.absoluteFill,
    borderRadius: PILL_RADIUS,
    borderWidth: 1.5,
    borderColor: colors.borderStrong,
  },
  pillReflection: {
    left: PILL_RADIUS - 6,
    right: PILL_RADIUS - 6,
  },
  pillLensClip: {
    ...StyleSheet.absoluteFill,
    borderRadius: PILL_RADIUS,
    overflow: 'hidden',
  },
  pillLensOrigin: {
    position: 'absolute',
  },
  brandRow: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: BubbleButtonGhostMetrics.gap,
    paddingHorizontal: BubbleButtonGhostMetrics.paddingHorizontal,
  },
  brandMark: {
    height: BRAND_ROW_HEIGHT,
    justifyContent: 'center',
  },
  brandText: {
    flex: 1,
    minWidth: 0,
    overflow: 'hidden',
  },
  brandNameSlot: {
    width: BRAND_NAME_WIDTH,
  },
  brandName: {
    color: colors.text,
    fontFamily: fontFamily.wordmark,
    fontWeight: 'normal',
    fontSize: 28,
    lineHeight: 36,
    letterSpacing: -1.1,
  },
  nav: {
    flex: 1,
    marginHorizontal: -SIDEBAR_MARGIN,
    marginVertical: -SCROLL_BLEED,
  },
  navContent: {
    position: 'relative',
    flexGrow: 1,
    paddingHorizontal: SIDEBAR_MARGIN,
    paddingVertical: SCROLL_BLEED,
  },
  navSpacer: {
    flexGrow: 1,
  },
  groups: {
    position: 'relative',
  },
  groupLabel: {
    color: colors.textMuted,
    fontFamily: fontFamily.semibold,
    fontWeight: '600',
    fontSize: 10.5,
    lineHeight: 14,
    letterSpacing: 0.6,
    paddingHorizontal: BubbleButtonGhostMetrics.paddingHorizontal,
    overflow: 'hidden',
  },
  navItem: {
    width: '100%',
    marginBottom: BubbleButtonGhostMetrics.spacing,
  },
  footer: {
    position: 'relative',
  },
  footerDivider: {
    position: 'absolute',
    left: 0,
    right: 0,
    top: 0,
    height: 1,
    backgroundColor: 'rgba(255, 255, 255, 0.55)',
  },
  mobileShell: {
    position: 'absolute',
    left: 26,
    right: 26,
    maxWidth: 420,
    alignSelf: 'center',
    paddingVertical: MOBILE_SHELL_PADDING,
    borderRadius: MOBILE_SHELL_RADIUS,
    zIndex: 30,
  },
  mobileShellEdge: {
    ...StyleSheet.absoluteFill,
    borderRadius: MOBILE_SHELL_RADIUS,
    borderWidth: 1,
    borderColor: colors.borderStrong,
  },
  mobileRow: {
    position: 'relative',
    flexDirection: 'row',
    alignItems: 'center',
    paddingHorizontal: 4,
  },
  mobileTabPress: {
    flex: 1,
    minWidth: 0,
  },
  mobileTab: {
    height: TAB_HEIGHT,
    alignItems: 'center',
    justifyContent: 'center',
    gap: 2,
    paddingHorizontal: 2,
    borderRadius: TAB_BADGE_RADIUS,
  },
  mobileTabIcon: {
    width: TAB_ICON_SIZE + 4,
    height: TAB_ICON_SIZE + 4,
    alignItems: 'center',
    justifyContent: 'center',
  },
  mobileTabIconLayer: {
    position: 'absolute',
    alignItems: 'center',
    justifyContent: 'center',
  },
  mobileTabLabelWrap: {
    alignSelf: 'stretch',
  },
  mobileTabLabelLayer: {
    position: 'absolute',
    left: 0,
    right: 0,
  },
  mobileTabLabel: {
    fontFamily: fontFamily.semibold,
    fontWeight: '600',
    fontSize: 10,
    letterSpacing: 0.1,
    textAlign: 'center',
  },
});

export default SideBar;
