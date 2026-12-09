import Head from 'expo-router/head';

import type { PageTitleProps } from '@/components/common/PageTitle';
import { pageTitle } from '@/constants/app';

export function PageTitle({ page }: PageTitleProps) {
  return (
    <Head>
      <title>{pageTitle(page)}</title>
    </Head>
  );
}
