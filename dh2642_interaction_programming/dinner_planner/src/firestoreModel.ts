// initialize Firebase app
import { initializeApp } from "firebase/app";
import { getFirestore, doc, setDoc, getDoc, Firestore, DocumentSnapshot, DocumentData } from "firebase/firestore";
import { getAuth, onAuthStateChanged, User } from "firebase/auth";
import type { DinnerModel } from "./dinnerModelInterface";
import { Dish } from "./dishInterface";

// uncomment the following lines when you have your firebaseConfig. Understand what the lines are doing!
import { firebaseConfig } from "./firebaseConfig";
const app = initializeApp(firebaseConfig);
const db = getFirestore(app);
const auth = getAuth();

/* Replace NN with your TW2_TW3 group number! */
const COLLECTION = "dinnerModel35";

// TODO: read the code above
// TODO: export the function connectToPersistence, it can be empty for starters
export function connectToPersistence(model: DinnerModel, watchFunction: (persistedPropertiesACB: () => [number, Dish[], number | null], persistModelACB: () => void) => void): void{
    let firestoreDoc: ReturnType<typeof doc>;

    // Keep writes disabled while the persisted state is being restored.
    model.ready = false;

    watchFunction(persistedPropertiesACB, persistModelACB);
    function persistedPropertiesACB(): [number, Dish[], number | null] {
        return [model.numberOfGuests, model.dishes, model.currentDishId];
    }

    function persistModelACB(): void{
        if (!model.ready || !model.user || !firestoreDoc) return;
        const writePromise= setDoc(firestoreDoc, {
            numberOfGuests: model.numberOfGuests,
            dishes: model.dishes,
            currentDishId: model.currentDishId,
        }, {merge:true});
        if (writePromise?.catch) writePromise.catch(console.error);
    }

    onAuthStateChanged(auth, function onAuthStateChangedACB(user: User | null): void {
        model.user = user;
        model.ready = false;

        if (!user) return;

        firestoreDoc = doc(db, COLLECTION, user.uid);
        getDoc(firestoreDoc).then(function restoreModelACB(snapshot: DocumentSnapshot<DocumentData, DocumentData>): void{
            const documentExists = typeof snapshot.exists === "function" ? snapshot.exists() : snapshot.exists;
            const data = documentExists ? snapshot.data() || {} : {};
            model.numberOfGuests= data.numberOfGuests ?? 2;
            model.dishes= data.dishes ?? [];
            model.currentDishId= data.currentDishId ?? null;
            model.ready= true;
        }).catch(function restoreErrorACB(error: unknown): void{
            console.error(error);
            model.numberOfGuests= 2;
            model.dishes= [];
            model.currentDishId= null;
            model.ready= true;
        });
    });

    /*
    getDoc(firestoreDoc).then(function restoreModelACB(snapshot: DocumentSnapshot<DocumentData, DocumentData>): void{
        const documentExists = typeof snapshot.exists === "function" ? snapshot.exists() : snapshot.exists;
        const data = documentExists ? snapshot.data() || {} : {};
        model.numberOfGuests= data.numberOfGuests ?? 2;
        model.dishes= data.dishes ?? [];
        model.currentDishId= data.currentDishId ?? null;
        model.ready= true;
    }).catch(function restoreErrorACB(error: string): void{
        console.error(error);
        model.numberOfGuests= 2;
        model.dishes= [];
        model.currentDishId= null;
        model.ready= true;
    });
    */
}


/*
Only for manual testing in Browser console by exposing them with Window
instead of keeping several resource variables as inaccessible local variables
*/

declare global {
    interface Window {
        db: Firestore;
        doc: typeof doc;
        setDoc: typeof setDoc;
    }
}

window.db = db;
// make doc and setDoc available at the Console for testing
window.doc = doc;
window.setDoc = setDoc;
