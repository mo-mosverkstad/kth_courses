import type { JSX } from "react";
import type { DinnerModel } from "./dinnerModelInterface";

export interface PresenterProps {
    model: DinnerModel
};

export type Presenter = (props: PresenterProps) => JSX.Element;
