import Svg, { Circle, G, Line, Path, Rect, type SvgProps } from 'react-native-svg';

import { palette } from '@/constants/themeColor';

const VIEW_BOX = { x: 119, y: 279, width: 806, height: 466 };
const FILL = palette.red;

export const MONJI_MARK_RATIO = VIEW_BOX.height / VIEW_BOX.width;

export type MonjiMarkProps = Omit<SvgProps, 'viewBox'>;

export function MonjiMark(props: MonjiMarkProps) {
  return (
    <Svg
      width="100%"
      height="100%"
      viewBox={`${VIEW_BOX.x} ${VIEW_BOX.y} ${VIEW_BOX.width} ${VIEW_BOX.height}`}
      {...props}
    >
      <G stroke={FILL} strokeWidth={52} strokeLinecap="round">
        <Line x1={250} y1={481} x2={156} y2={515} />
        <Line x1={762} y1={447} x2={888} y2={317} />
      </G>
      <G fill={FILL}>
        <Circle cx={156} cy={515} r={37} />
        <Circle cx={888} cy={317} r={37} />
        <Rect x={340} y={640} width={50} height={70} />
        <Rect x={610} y={640} width={50} height={70} />
        <Rect x={304} y={698} width={122} height={46} rx={23} />
        <Rect x={574} y={698} width={122} height={46} rx={23} />
        <Path
          fillRule="evenodd"
          d="M365 279H635A135 135 0 0 1 770 414V516A135 135 0 0 1 635 651H365A135 135 0 0 1 230 516V414A135 135 0 0 1 365 279ZM354 410A27 27 0 0 0 327 437V459A27 27 0 0 0 354 486H376A27 27 0 0 0 403 459V437A27 27 0 0 0 376 410ZM624 410A27 27 0 0 0 597 437V459A27 27 0 0 0 624 486H646A27 27 0 0 0 673 459V437A27 27 0 0 0 646 410Z"
        />
      </G>
    </Svg>
  );
}

export default MonjiMark;
