\---

title: "SUM COUNTER"

github: "https://github.com/KingsStarDV/Sum-Counter"

description: "none for now!\\n"

created\_at: "2026-11-28"

total\_time: "15h 30m"

\---



\# November 29, 2026: Started and Completed the Schematics



started with making a custom rp2040 based board.

so, i follow this tutorial- https://blueprint.hackclub.com/starter-projects/devboard

.

follow it line by line except for the part of pcb layouts.

Then i also made some changes to the design.

added some switches and rotary encoder for the controls.

then also added Header Pins for the DISPLAY.



Also added a RTC for accurate time tracking.

Next, mapped the rest of the GPIO pins and SCLK and SDIO to extra connectors.

!\[](https://fabricate.hackclub-assets.com/559be2d418a1eae85e9686eec1c611b523269e829100ec03783f9cf93754e0f1/image-png/Screenshot%202026-11-29%20111326.png)



!\[](https://fabricate.hackclub-assets.com/4fa79001a00f1aa526889a91879db6eb87472bb3b257c406528a4e689f97abb3/image-png/Screenshot%202026-11-29%20111323.png)

!\[](https://fabricate.hackclub-assets.com/293ddb1e0b99af57e2ccdc89077853c855cabcd24daf2abe1fc9b240193f47c9/image-png/Screenshot%202026-11-29%20194240.png)





Finally here is how the schematic looks when completed. \[in my schematic, i have changes the capacitor in parallel to crystal oscillator to 9pF from the original 15pF from the tutorial to match my oscillator]

!\[](https://fabricate.hackclub-assets.com/48cb4ecbc12b59547b79546d02569086aa6556e5f39ed58b9002a7f933c77baa/image-png/Screenshot%202026-11-29%20194251.png)



Then started to source components and assign footprints at the same time.

it wasnt difficult but it was a lenghty process.

after some time i completed the sourcing and also completed assigning the footprints.

!\[](https://fabricate.hackclub-assets.com/863ab4285ead3dbc07f1475fe9b06a69bc16cb38c9a1e735173f315e1186f36f/image-png/Screenshot%202026-11-29%20194222.png)









Next i m going to make the PCB.



\*\*Total time spent: 4h 30m\*\*



\# December 2, 2026: Designed the PCB



Started with placing the components in the pcb.

i didnt followed the blueprint tutorial for this part, because that toturial wasnt for the design that i wanted.



Firstly connected all the decoupling capacitor.



!\[](https://fabricate.hackclub-assets.com/e5476fef77d1e3db46f1986541b92a1f3ddac57d896a4d1235517ecc341f0e32/image-png/Screenshot%202026-11-30%20122956.png)





Then traced the FLASH MEMORY.



!\[](https://fabricate.hackclub-assets.com/3c3b0ab39bfca7850bea182982bc47d173cc677058439916e589c02e999d024e/image-png/Screenshot%202026-11-30%20122959.png)

After this the basic rp2040 design was complete.

!\[](https://fabricate.hackclub-assets.com/4926768ba2220d396eae2243ad3d4bf1c652459acac17f392b21af2888dbdee3/image-png/Screenshot%202026-11-30%20202434.png)



then i added the pins and traces for the display, rotary encoder, switches and RTC.

I also used 4 layers for the pcb. originally i thought to use one layer as a ground layer for all the components, but as the components started to crowd and tracing became physically impossible i was forced to use ground layer for routing some traces.

For ex: \[here the golden/yellow trace is the ground layer.]

!\[](https://fabricate.hackclub-assets.com/d7bfc7272c90b6e7c4f3a2f78abb8375c3f8157c3e9f2874041b63e09c1af19d/image-png/Screenshot%202026-11-30%20133925.png)



Then i went to jlcpcb and tried looking for its production costs for my design.

and after uploading the gerber file, i found that THEY CHARGE EXTRA FOR USING 0.15/0.30 mm via, which i had used all over the pcb.

also the pcb dimension exceeded 100mm in length, which significantly increased the price for the pcb.

After asking for some help in slack, i decided to redesign.

This time i will keep the dimension -under 100mm and also use standard via size.

....................................................................................



Some thing that i realised that i could have done in the first design:

\- Use the back layer for placing components instead of using it just for tracing.

\- design for compact and plan every pin trace in advance.



Started wih placing the rp2040 and all the decoupling capacitor.

all capacitors were placed on the back layer this time. Even placed the flash memory on the other side.

!\[](https://fabricate.hackclub-assets.com/ed2fccf979961a39b70a3bdff788519ce8369873265717a490617bf72bdb945e/image-png/Screenshot%202026-12-01%20112513.png)



Then placed the switches- 



!\[](https://fabricate.hackclub-assets.com/4a514deac9370e22f143a163cf81cce623b90d5e577399cd41abffd76ada9df8/image-png/Screenshot%202026-12-01%20130635.png)





And after doing some more tracing of the header pins and the usb c port-

!\[](https://fabricate.hackclub-assets.com/965c6174cd0be7ff52db3205a7961dca3161b2a98b3090fa8e9e380fa998f38a/image-png/Screenshot%202026-12-01%20130644.png)

!\[](https://fabricate.hackclub-assets.com/bb2f64f629e21922a86327eaca787fe97c08c2b8bedd8f9763969605ddfdd40f/image-png/Screenshot%202026-12-02%20153807.png)

!\[uploading…](#upload-2)



\*\*Total time spent: 7h 30m\*\*



\# December 5, 2026: CAD Design



I started with exporting the PCB from kicad as a step file.

!\[](https://fabricate.hackclub-assets.com/bb2f64f629e21922a86327eaca787fe97c08c2b8bedd8f9763969605ddfdd40f/image-png/Screenshot%202026-12-02%20153807.png)



\*\*\[NOTE- THE PINS IN THE PCB IN THE CAD MODEL ARE OF NO USE IN REAL BUILD. I WILL NOT ATTACH PINS TO PCB IN THE REAL BUILD.]\*\*



First made a simple box type shape.

!\[](https://fabricate.hackclub-assets.com/3aa2c35e536bb873ad6218ef83d590a15d0e49ea4e2b261a52d18a8906140483/image-png/Screenshot%202026-12-05%20140927.png)







After some fillets-

!\[](https://fabricate.hackclub-assets.com/01b46618ab8a9abe074c4d1c3c2eb3abf4e476d8dd62a00a427c18488b19b857/image-png/Screenshot%202026-12-05%20140941.png)





Then added a extra feature to act as a pen stand for my table-

!\[](https://fabricate.hackclub-assets.com/e8831deca7f326e155439b5cf8104683e40b78a8271b02f8381c27cc62bf5267/image-png/Screenshot%202026-12-05%20140954.png)

NExt added some mounting extrusion for the screen-

!\[](https://fabricate.hackclub-assets.com/bf3ee28d23a323caca0eb7dcae750622c3b04496bdaff9b8770c42488d7cdaf5/image-png/Screenshot%202026-12-05%20141003.png)

!\[](https://fabricate.hackclub-assets.com/8b82b0a4df25c7d33bec25f869dd2eae3e07369a9f8a21ca9d44fb4400546df3/image-png/Screenshot%202026-12-04%20104833.png)

After assembly of the screen, pcb and switches-

!\[](https://fabricate.hackclub-assets.com/c02de273948a9e2e5d7816e7487b7fb32ff12fee810c402a25f9cc2219f0001a/image-png/Screenshot%202026-12-04%20104941.png)

............



Then added a rotary encoder to the assembly.

to do that i had to cut a circle out of the top lid part and make a small platform on the base part-

!\[](https://fabricate.hackclub-assets.com/d8a3da42506fbf1b6d86367c2798c9a51c74f348dbb3cbe79f4d38dbcfdef23b/image-png/Screenshot%202026-12-05%20143124.png)





....



The complete assmebly looks like this-

!\[](https://fabricate.hackclub-assets.com/b2ea0d74481cd7449c6cd03d03e726e4bdc0d18f504faf87b89c518f22b294c2/image-png/Screenshot%202026-12-05%20143102.png)



\*\*Total time spent: 3h 30m\*\*



