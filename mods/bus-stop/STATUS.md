# Bus Stop

Purpose: A ticket seller at Pala's bus station who talks the player through a bus ride; for now the prototype of Dialog System, paying a diamond in place of the trip.
Stage: active

## Features

- [done] The seller at Pala's station, by the route signs, with the use hand on him
- [done] His three recorded lines: the greeting, the ticket and the goodbye, voiced with subtitles
- [done] The four corner stops, each by the landmark nearest it ("Oil refinery (NW)"), and "I changed my mind" to pick from; a stop gives one diamond
- [new] The ticket's price and the ride itself, once the dialog's meaning is settled
- [new] A small crowd waiting for the bus by the seller: six civilians sitting, standing and talking to each other, posed in place, and a boombox among them playing the radio's songs

## To validate

- At Pala's bus station: Use on the seller, hear the greeting, pick a stop from the list, get a diamond; "I changed my mind" plays the leave line; after either, the view is free while he talks - fc2drive only

## Approvals

## Checks

## Release order

- after dialog-system's first release

## Collisions
- wildlife-overhaul: deploy apart - sound ids 0x00FF0000-07 in both; user 2026-11-28: both WIP, not fixed for now
