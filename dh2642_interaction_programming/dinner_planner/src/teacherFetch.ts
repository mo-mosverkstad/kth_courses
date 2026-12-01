/*
 Added types to fetch protection of pathologically excessive fetching API requests
 from fetch function being monkey-patched by teacher
 */

const normalFetch= window.fetch;

const lastFetch: FetchRecord[] = [{time: Date.now()}];

const message= `fetch() will stop working now, because the last 10 fetches were made in less than 15 miliseconds.
The code is still in an infinite re-render/infinite loop, and that will heat up your CPU.
To stop that, open Developer Tools and Reload ASAP. Then the code will pause. Check the Call Stack!
Look for useEffect() with no second parameter, or for state changes during render, since that triggers re-render.
`;

interface FetchRecord {
    url?: RequestInfo | URL;
    time: number;
}

window.fetch=function(url: RequestInfo | URL, params?: RequestInit){
    lastFetch.push({url, time:Date.now()});
    if(lastFetch.length>10 && lastFetch.slice(-1)[0].time - lastFetch.slice(-10)[0].time < 15){
        const fetches= lastFetch.slice(-10).map(x=>x.url+"\n").join("");
        
        console.warn("Execution will now pause because the last 10 fetches were made in less than 15 miliseconds. URLs below. \n"+
                     "Check the **Call Stack** to see where the offending call comes from!\n "+ fetches);
        document.body.innerText= message+fetches;
        throw new Error(message+fetches);
    }
    return normalFetch(url, params);
};

// removing stupid react router warnings from the console
function testWarnCB(param: string){
    return param?.indexOf && param.indexOf("React Router Future Flag Warning")!=-1;
}

const oldConsoleWarn= console.warn;

console.warn= function(...params: string[]){
    if(!params?.find(testWarnCB))
	oldConsoleWarn(...params);
}


console.log("DH2642 fetch() infinite re-render protection installed");
