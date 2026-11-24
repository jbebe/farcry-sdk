"""The ticket seller at Pala's bus station. Each stop gives a diamond for now; the ticket's price is for
later. The four corner stops are each named by the landmark nearest it."""
GESTURE = "bodywhawha_gestlayer_a1_intlow"
TICKET = [("say", "after_pick"), ("give_diamonds", 1)]

DIALOG = {
    "name": "ticketseller",
    "npc": 2099000000000000301,
    "character": 33,
    "goodbye": "leave_early",
    "goodbye_text": "I changed my mind",
    "lines": {
        "greet": {
            "audio": "../assets/What is you want here mister Have no car to travel to massacre place.mp3",
            "text": "What is you want here, mister? Have no car to travel to massacre place?",
            "gesture": GESTURE,
        },
        "after_pick": {
            "audio": "../assets/That will be one diamond in my hand for the ticket.mp3",
            "text": "That will be one diamond in my hand for the ticket.",
            "gesture": GESTURE,
        },
        "leave_early": {
            "audio": "../assets/No deal You found cah Find one for me too.mp3",
            "text": "No deal? You found car? Find one for me too.",
            "gesture": GESTURE,
        },
    },
    "flow": [
        ("say", "greet"),
        ("choose", [
            ("Oil refinery (NW)", TICKET),
            ("Old fort (NE)", TICKET),
            ("Airfield (SW)", TICKET),
            ("Shantytown (SE)", TICKET),
        ]),
    ],
}
