import { Fragment } from "vue";

export const VueFragment = Fragment as unknown as (props: { children?: React.ReactNode }) => React.JSX.Element;