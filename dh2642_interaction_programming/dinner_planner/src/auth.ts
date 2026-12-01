import { initializeApp } from "firebase/app";
import {firebaseConfig} from "./firebaseConfig.js";
import { getAuth, signInWithPopup, GoogleAuthProvider, signOut, Auth, UserCredential, createUserWithEmailAndPassword, signInWithEmailAndPassword} from "firebase/auth";

/* Internal private authentication variables, must not be accessed and corrupted from outside */
const app= initializeApp(firebaseConfig);
const auth = getAuth(app);

// To enable authentication in your firebase project, go to "all products", choose Authentication,
/// then add a provider, choose the Google provider, enable it with its tickbox
// documentation: https://firebase.google.com/docs/auth/web/google-signin
// look for other providers!
let provider: GoogleAuthProvider | undefined;

export const authModel = {
    getAuth(): Auth {
        return auth;
    },

    getProvider(): GoogleAuthProvider{
        if (!provider) provider = new GoogleAuthProvider();
        return provider;
    },

    signInGoogleWithPopup(): Promise<UserCredential>{
        return signInWithPopup(auth, this.getProvider());
    },

    signOutGoogle(): void{
        signOut(auth);
    },

    signInWithEmailAndPassword(username: string, password: string): Promise<UserCredential>{
        return signInWithEmailAndPassword(auth, username, password);
    },

    createUserWithEmailAndPassword(username: string, password: string): Promise<UserCredential>{
        return createUserWithEmailAndPassword(auth, username, password);
    },
}
