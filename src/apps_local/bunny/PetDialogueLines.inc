// Lines written for this port, in the rabbit's voice. Included inside kEntries[] in PetDialogue.cpp.
// Ids start at 2000; Bunny's own table stops at 1242. Groups: feed, pet and play (general, then by
// personality), talk by love and about reading, idle chatter, dreams, time of day, homecoming.

// Feed: any stage
    {2000U, PetDialogueContext::Feed, kFirstStage, kLastStage, 0U, 100U, "CRUNCH. CRUNCH. TEN OUT OF TEN."},
    {2001U, PetDialogueContext::Feed, kFirstStage, kLastStage, 0U, 100U, "THE CARROT FAIRY SENDS REGARDS."},
    {2002U, PetDialogueContext::Feed, kFirstStage, kLastStage, 0U, 100U, "FOR SCIENCE, ONE MORE BITE."},
    {2003U, PetDialogueContext::Feed, kFirstStage, kLastStage, 0U, 100U, "I'LL REVIEW THIS MEAL LATER."},
    {2004U, PetDialogueContext::Feed, kFirstStage, kLastStage, 0U, 100U, "IS THIS WHAT JOY TASTES LIKE?"},
    {2005U, PetDialogueContext::Feed, kFirstStage, kLastStage, 0U, 100U, "MY BELLY SENDS ITS THANKS."},
    {2006U, PetDialogueContext::Feed, kFirstStage, kLastStage, 0U, 100U, "SNACK TIME IS MY FAVORITE TIME."},
    {2007U, PetDialogueContext::Feed, kFirstStage, kLastStage, 0U, 100U, "I CHEWED. I BELIEVE IN CHEWING."},

// Pet: any stage
    {2008U, PetDialogueContext::Pet, kFirstStage, kLastStage, 0U, 100U, "RIGHT BEHIND THE EAR. PERFECT."},
    {2009U, PetDialogueContext::Pet, kFirstStage, kLastStage, 0U, 100U, "MY EARS SAY THANK YOU."},
    {2010U, PetDialogueContext::Pet, kFirstStage, kLastStage, 0U, 100U, "I'M MELTING. DO NOT STOP."},
    {2011U, PetDialogueContext::Pet, kFirstStage, kLastStage, 0U, 100U, "BEST PART OF MY DAY. NO NOTES."},
    {2012U, PetDialogueContext::Pet, kFirstStage, kLastStage, 0U, 100U, "WHAT WAS I WORRIED ABOUT? GONE."},
    {2013U, PetDialogueContext::Pet, kFirstStage, kLastStage, 0U, 100U, "THE FLUFF APPRECIATES THIS."},
    {2014U, PetDialogueContext::Pet, kFirstStage, kLastStage, 0U, 100U, "MORE OF THAT, PLEASE. EVEN MORE."},
    {2015U, PetDialogueContext::Pet, kFirstStage, kLastStage, 0U, 100U, "MY HEART WENT THUMP THUMP."},

// Play: any stage
    {2016U, PetDialogueContext::Play, kFirstStage, kLastStage, 0U, 100U, "ZOOM! DID YOU SEE THAT?"},
    {2017U, PetDialogueContext::Play, kFirstStage, kLastStage, 0U, 100U, "THE BALL STARTED IT."},
    {2018U, PetDialogueContext::Play, kFirstStage, kLastStage, 0U, 100U, "I'M ALMOST A CHAMPION."},
    {2019U, PetDialogueContext::Play, kFirstStage, kLastStage, 0U, 100U, "HOP FIRST, THINK LATER."},
    {2020U, PetDialogueContext::Play, kFirstStage, kLastStage, 0U, 100U, "WATCH ME DO A SPIN! MOSTLY SPIN."},
    {2021U, PetDialogueContext::Play, kFirstStage, kLastStage, 0U, 100U, "THE BALL AND I ARE RIVALS."},
    {2022U, PetDialogueContext::Play, kFirstStage, kLastStage, 0U, 100U, "AGAIN! AGAIN! OKAY, AGAIN!"},
    {2023U, PetDialogueContext::Play, kFirstStage, kLastStage, 0U, 100U, "I TRAINED FOR THIS. A LITTLE."},

// Feed: Foodie (youth and adult)
    {2024U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "A SNACK FIT FOR A CRITIC.", PetPersonalityBranch::Foodie},
    {2025U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "NOTES OF CARROT AND OPTIMISM.", PetPersonalityBranch::Foodie},
    {2026U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "CHEF'S KISS. TO ME. FROM ME.", PetPersonalityBranch::Foodie},
    {2027U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "I WOULD LIKE THE RECIPE, PLEASE.", PetPersonalityBranch::Foodie},
    {2028U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "THIS DESERVES A SECOND HELPING.", PetPersonalityBranch::Foodie},

// Feed: Affectionate (youth and adult)
    {2029U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "FOOD TASTES BETTER NEAR YOU.", PetPersonalityBranch::Affectionate},
    {2030U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "YOU REMEMBERED. THANK YOU.", PetPersonalityBranch::Affectionate},
    {2031U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "A SNACK AND A FRIEND. PERFECT.", PetPersonalityBranch::Affectionate},
    {2032U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "I'LL SAVE YOU A BITE. MAYBE.", PetPersonalityBranch::Affectionate},

// Feed: Active (youth and adult)
    {2033U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "FUEL FOR THE NEXT ADVENTURE!", PetPersonalityBranch::Active},
    {2034U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "CARROTS: THE ATHLETE'S CHOICE.", PetPersonalityBranch::Active},
    {2035U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "NOW I CAN RUN A WHOLE LAP.", PetPersonalityBranch::Active},
    {2036U, PetDialogueContext::Feed, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "REFUELED. WHERE'S THE TRAIL?", PetPersonalityBranch::Active},

// Pet: Foodie (youth and adult)
    {2037U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "GOOD. NOW, ABOUT THAT SNACK...", PetPersonalityBranch::Foodie},
    {2038U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "ALMOST AS GOOD AS A CARROT.", PetPersonalityBranch::Foodie},
    {2039U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "PETTING AND PLANNING DINNER.", PetPersonalityBranch::Foodie},
    {2040U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "MY EARS HEARD A SNACK RUSTLE.", PetPersonalityBranch::Foodie},

// Pet: Affectionate (youth and adult)
    {2041U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "I LOVE THIS. I LOVE YOU. OKAY.", PetPersonalityBranch::Affectionate},
    {2042U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "WE ARE VERY CLOSE. I DECIDED.", PetPersonalityBranch::Affectionate},
    {2043U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "STAY JUST A LITTLE LONGER.", PetPersonalityBranch::Affectionate},
    {2044U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "YOU'RE MY FAVORITE PERSON. FACT.", PetPersonalityBranch::Affectionate},
    {2045U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "MY HEART IS DOING A DANCE.", PetPersonalityBranch::Affectionate},

// Pet: Active (youth and adult)
    {2046U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "MUSCLES RELAXING. FOR NOW.", PetPersonalityBranch::Active},
    {2047U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "A BREAK BEFORE THE NEXT LAP.", PetPersonalityBranch::Active},
    {2048U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "NICE. NOW LET'S GO RUN!", PetPersonalityBranch::Active},
    {2049U, PetDialogueContext::Pet, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "THE TRAINER APPROVES.", PetPersonalityBranch::Active},

// Play: Foodie (youth and adult)
    {2050U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "I PLAY FOR THE SNACK AFTER.", PetPersonalityBranch::Foodie},
    {2051U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "RUNNING MAKES ROOM FOR DESSERT.", PetPersonalityBranch::Foodie},
    {2052U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "I BURNED TWO CARROTS' WORTH!", PetPersonalityBranch::Foodie},
    {2053U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "BALL GAMES MAKE ME HUNGRY.", PetPersonalityBranch::Foodie},

// Play: Affectionate (youth and adult)
    {2054U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "PLAYING WITH YOU IS THE BEST.", PetPersonalityBranch::Affectionate},
    {2055U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "WATCH ME! WATCH ME! WATCH ME!", PetPersonalityBranch::Affectionate},
    {2056U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "I'LL LET YOU WIN. MAYBE.", PetPersonalityBranch::Affectionate},
    {2057U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "WE'RE A GREAT TEAM, YOU AND I.", PetPersonalityBranch::Affectionate},

// Play: Active (youth and adult)
    {2058U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "NEW PERSONAL BEST! PROBABLY.", PetPersonalityBranch::Active},
    {2059U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "FASTEST RABBIT IN THE ROOM!", PetPersonalityBranch::Active},
    {2060U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "THE RUG IS MY RACETRACK.", PetPersonalityBranch::Active},
    {2061U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "HOP, SKIP, AND A VICTORY LAP!", PetPersonalityBranch::Active},
    {2062U, PetDialogueContext::Play, PetLifeStage::Youth, PetLifeStage::Adult, 0U, 100U, "ANOTHER ROUND? I'M WARMING UP.", PetPersonalityBranch::Active},

// Talk: still getting to know you (love 0 to 34)
    {2063U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 34U, "HELLO. I'M PRACTICING HELLO."},
    {2064U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 34U, "ARE YOU THE CARROT PERSON?"},
    {2065U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 34U, "I'M NOT SHY. I'M OBSERVING."},
    {2066U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 34U, "PLEASE DON'T MAKE SUDDEN MOVES."},
    {2067U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 34U, "I LIKE YOU. A LITTLE. FROM HERE."},
    {2068U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 34U, "THIS ROOM IS BIG. YOU'RE BIGGER."},
    {2069U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 34U, "I HAVE QUESTIONS. NOT TODAY."},
    {2070U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 34U, "MAY I SIT NEAR YOU? ONLY NEAR."},

// Talk: warming up (love 35 to 69)
    {2071U, PetDialogueContext::Talk, kFirstStage, kLastStage, 35U, 69U, "TELL ME ABOUT YOUR DAY. BRIEFLY."},
    {2072U, PetDialogueContext::Talk, kFirstStage, kLastStage, 35U, 69U, "I WAS THINKING ABOUT CARROTS."},
    {2073U, PetDialogueContext::Talk, kFirstStage, kLastStage, 35U, 69U, "NICE VOICE. FOR A GIANT."},
    {2074U, PetDialogueContext::Talk, kFirstStage, kLastStage, 35U, 69U, "I'M GLAD IT'S YOU AGAIN."},
    {2075U, PetDialogueContext::Talk, kFirstStage, kLastStage, 35U, 69U, "SECRET: I'M A BUNNY. SHH."},
    {2076U, PetDialogueContext::Talk, kFirstStage, kLastStage, 35U, 69U, "WHAT'S YOUR FAVORITE VEGETABLE?"},
    {2077U, PetDialogueContext::Talk, kFirstStage, kLastStage, 35U, 69U, "I'VE BEEN PRACTICING MY HOPS."},
    {2078U, PetDialogueContext::Talk, kFirstStage, kLastStage, 35U, 69U, "SIT WITH ME. THE RUG IS SOFT."},

// Talk: close friends (love 70 to 100)
    {2079U, PetDialogueContext::Talk, kFirstStage, kLastStage, 70U, 100U, "I SAVED YOU THE BEST SPOT."},
    {2080U, PetDialogueContext::Talk, kFirstStage, kLastStage, 70U, 100U, "JUST SITTING HERE IS ENOUGH."},
    {2081U, PetDialogueContext::Talk, kFirstStage, kLastStage, 70U, 100U, "YOU'RE MY FAVORITE GIANT."},
    {2082U, PetDialogueContext::Talk, kFirstStage, kLastStage, 70U, 100U, "I TOLD THE PLANT ABOUT YOU."},
    {2083U, PetDialogueContext::Talk, kFirstStage, kLastStage, 70U, 100U, "IF YOU LEAVE, I WILL FEEL IT."},
    {2084U, PetDialogueContext::Talk, kFirstStage, kLastStage, 70U, 100U, "HOME IS WHERE YOU ARE. AND HERE."},
    {2085U, PetDialogueContext::Talk, kFirstStage, kLastStage, 70U, 100U, "MY LAST CARROT? HALF IS YOURS."},
    {2086U, PetDialogueContext::Talk, kFirstStage, kLastStage, 70U, 100U, "THANK YOU FOR COMING BACK."},

// Talk: about reading (any love, any stage)
    {2087U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 100U, "IS THE BOOK GOOD? ASKING FOR ME."},
    {2088U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 100U, "I READ ONE PAGE. IT WAS BLANK."},
    {2089U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 100U, "READ ME A LINE. JUST ONE."},
    {2090U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 100U, "ARE THERE RABBITS IN YOUR BOOK?"},
    {2091U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 100U, "I HOPE THE BUNNY SURVIVES."},
    {2092U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 100U, "I LOVE THE SOUND OF PAGE TURNS."},
    {2093U, PetDialogueContext::Talk, kFirstStage, kLastStage, 0U, 100U, "TAKE YOUR TIME. I'LL WAIT."},

// Idle chatter
    {2094U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I SHOULD HAVE BEEN A WIZARD."},
    {2095U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I WAS GOING TO DO SOMETHING."},
    {2096U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "MY HOBBIES: NAPPING AND SNACKS."},
    {2097U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "THE RUG AND I HAVE A DEAL."},
    {2098U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "SOMEONE'S BEEN MOVING THE BALL."},
    {2099U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I CAN HEAR THE CARROTS GROWING."},
    {2100U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "WHAT IF I'M THE GIANT ONE?"},
    {2101U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "ONE DAY I'LL REACH THE SHELF."},
    {2102U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "THE PLANT KEEPS STARING AT ME."},
    {2103U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I'M PRACTICING LOOKING CUTE."},
    {2104U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "TODAY'S PLAN: HOP. THEN REST."},
    {2105U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "DOES THE MOON LIKE CARROTS?"},
    {2106U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I MADE A LIST. IT'S ALL SNACKS."},
    {2107U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "THE WINDOW IS MY TV."},
    {2108U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "EVERYTHING IS A TOY IF YOU TRY."},
    {2109U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I FOUND A SPOT. IT'S MY SPOT."},
    {2110U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "HOPPING ON THE LEFT FOOT TODAY."},
    {2111U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I'M NOT LOST. I'M EXPLORING."},
    {2112U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "THE PHOTO FRAME IS WATCHING."},
    {2113U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "WHAT'S THE SOUND OF ONE HOP?"},
    {2114U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I ALMOST CAUGHT MY TAIL."},
    {2115U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "NAP FIRST, QUESTIONS LATER."},
    {2116U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "THIS ROOM NEEDS MORE CARROTS."},
    {2117U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "MY EARS ARE ANTENNAS."},
    {2118U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "WHO NEEDS WI-FI? I HAVE EARS."},
    {2119U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I WONDER WHAT'S UNDER THE RUG."},
    {2120U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "SHH. I'M DOING SOMETHING SECRET."},
    {2121U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "IF I STAND STILL, I'M FURNITURE."},
    {2122U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "I TASTED A DREAM. IT WAS CARROT."},
    {2123U, PetDialogueContext::Idle, kFirstStage, kLastStage, 0U, 100U, "BOOKS ARE JUST QUIET FRIENDS."},

// Dreams (while asleep)
    {2124U, PetDialogueContext::Sleep, kFirstStage, kLastStage, 0U, 100U, "DREAMING OF A GIANT CARROT."},
    {2125U, PetDialogueContext::Sleep, kFirstStage, kLastStage, 0U, 100U, "THE BALL IS CHASING ME. HELP."},
    {2126U, PetDialogueContext::Sleep, kFirstStage, kLastStage, 0U, 100U, "I'M FLYING. MY EARS ARE WINGS."},
    {2127U, PetDialogueContext::Sleep, kFirstStage, kLastStage, 0U, 100U, "ZZZ... SOFT RUG... ZZZ..."},
    {2128U, PetDialogueContext::Sleep, kFirstStage, kLastStage, 0U, 100U, "A CARROT TALKED TO ME. RUDE."},
    {2129U, PetDialogueContext::Sleep, kFirstStage, kLastStage, 0U, 100U, "ZZZ... NO ZOOMIES... ZZZ..."},
    {2130U, PetDialogueContext::Sleep, kFirstStage, kLastStage, 0U, 100U, "I'M A CHAMPION IN MY DREAMS."},
    {2131U, PetDialogueContext::Sleep, kFirstStage, kLastStage, 0U, 100U, "ZZZ... ONE MORE CARROT... ZZZ..."},

// Time of day: morning (05:00 to 11:59)
    {2132U, PetDialogueContext::Morning, kFirstStage, kLastStage, 0U, 100U, "GOOD MORNING! CARROT, PLEASE."},
    {2133U, PetDialogueContext::Morning, kFirstStage, kLastStage, 0U, 100U, "THE SUN IS UP. SO AM I. MOSTLY."},
    {2134U, PetDialogueContext::Morning, kFirstStage, kLastStage, 0U, 100U, "MORNING! WHAT'S THE PLAN TODAY?"},
    {2135U, PetDialogueContext::Morning, kFirstStage, kLastStage, 0U, 100U, "I SLEPT GREAT. THE RUG HELPED."},
    {2136U, PetDialogueContext::Morning, kFirstStage, kLastStage, 0U, 100U, "EARLY BIRD? I'M AN EARLY BUNNY."},
    {2137U, PetDialogueContext::Morning, kFirstStage, kLastStage, 0U, 100U, "BREAKFAST IS THE BEST MEAL."},

// Time of day: afternoon (12:00 to 17:59)
    {2138U, PetDialogueContext::Afternoon, kFirstStage, kLastStage, 0U, 100U, "AFTERNOON! STRETCH TIME."},
    {2139U, PetDialogueContext::Afternoon, kFirstStage, kLastStage, 0U, 100U, "IS IT SNACK O'CLOCK YET?"},
    {2140U, PetDialogueContext::Afternoon, kFirstStage, kLastStage, 0U, 100U, "THE SUN IS TOO WARM FOR ZOOMIES."},
    {2141U, PetDialogueContext::Afternoon, kFirstStage, kLastStage, 0U, 100U, "A NAP SOUNDS LIKE A GOOD IDEA."},
    {2142U, PetDialogueContext::Afternoon, kFirstStage, kLastStage, 0U, 100U, "HALFWAY THROUGH THE DAY. HOP ON!"},

// Time of day: evening (18:00 to 22:59)
    {2143U, PetDialogueContext::Evening, kFirstStage, kLastStage, 0U, 100U, "GOOD EVENING! HOW WAS YOUR DAY?"},
    {2144U, PetDialogueContext::Evening, kFirstStage, kLastStage, 0U, 100U, "THE WINDOW'S GETTING DARK. COZY."},
    {2145U, PetDialogueContext::Evening, kFirstStage, kLastStage, 0U, 100U, "TIME FOR A BEDTIME STORY."},
    {2146U, PetDialogueContext::Evening, kFirstStage, kLastStage, 0U, 100U, "I'M WINDING DOWN. HOPS: ZERO."},
    {2147U, PetDialogueContext::Evening, kFirstStage, kLastStage, 0U, 100U, "DINNER, THEN CUDDLES."},
    {2148U, PetDialogueContext::Evening, kFirstStage, kLastStage, 0U, 100U, "THE STARS ARE COMING OUT."},

// Time of day: night (23:00 to 04:59)
    {2149U, PetDialogueContext::Night, kFirstStage, kLastStage, 0U, 100U, "IT'S LATE. YOU SHOULD SLEEP TOO."},
    {2150U, PetDialogueContext::Night, kFirstStage, kLastStage, 0U, 100U, "WHY ARE WE UP? NOT COMPLAINING."},
    {2151U, PetDialogueContext::Night, kFirstStage, kLastStage, 0U, 100U, "THE WHOLE WORLD IS ASLEEP. SHH."},
    {2152U, PetDialogueContext::Night, kFirstStage, kLastStage, 0U, 100U, "ONE MORE PAGE? OKAY. JUST ONE."},
    {2153U, PetDialogueContext::Night, kFirstStage, kLastStage, 0U, 100U, "MY EARS ARE VERY SLEEPY."},
    {2154U, PetDialogueContext::Night, kFirstStage, kLastStage, 0U, 100U, "GO TO BED. I'LL KEEP WATCH."},

// Homecoming: Foodie souvenir
    {2155U, PetDialogueContext::Homecoming, kFirstStage, kLastStage, 0U, 100U, "LOOK! I FOUND A GIANT CARROT!", PetPersonalityBranch::Foodie},
    {2156U, PetDialogueContext::Homecoming, kFirstStage, kLastStage, 0U, 100U, "I TASTED EVERYTHING ON THE WAY.", PetPersonalityBranch::Foodie},
    {2157U, PetDialogueContext::Homecoming, kFirstStage, kLastStage, 0U, 100U, "THE BEST SNACKS ARE OUTSIDE!", PetPersonalityBranch::Foodie},

// Homecoming: Affectionate souvenir
    {2158U, PetDialogueContext::Homecoming, kFirstStage, kLastStage, 0U, 100U, "I PICKED THIS FLOWER FOR YOU.", PetPersonalityBranch::Affectionate},
    {2159U, PetDialogueContext::Homecoming, kFirstStage, kLastStage, 0U, 100U, "I MISSED YOU THE WHOLE TIME.", PetPersonalityBranch::Affectionate},
    {2160U, PetDialogueContext::Homecoming, kFirstStage, kLastStage, 0U, 100U, "I THOUGHT OF YOU EVERY HOP.", PetPersonalityBranch::Affectionate},

// Homecoming: Active souvenir
    {2161U, PetDialogueContext::Homecoming, kFirstStage, kLastStage, 0U, 100U, "I BROUGHT BACK A TROPHY STICK!", PetPersonalityBranch::Active},
    {2162U, PetDialogueContext::Homecoming, kFirstStage, kLastStage, 0U, 100U, "THE TRAIL WAS AMAZING!", PetPersonalityBranch::Active},
    {2163U, PetDialogueContext::Homecoming, kFirstStage, kLastStage, 0U, 100U, "I CLIMBED THE BIG HILL!", PetPersonalityBranch::Active},
