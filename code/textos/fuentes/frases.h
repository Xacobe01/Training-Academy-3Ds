// Lo que dice el entrenador cuando no estas haciendo una serie. Una frase por linea.
// Caben tres lineas del bocadillo: unas 80 letras.
#pragma once
enum { SAY_QUOTE, SAY_TIP, SAY_FACT };
static const struct { unsigned char kind; const char *s; } SAY[] = {
    {SAY_TIP, "Cuando llegues al tope de repeticiones en todas las series, sube el peso."},
    {SAY_TIP, "RIR 1 es parar cuando aún te queda una repetición buena."},
    {SAY_TIP, "Baja el peso despacio. La bajada también cuenta."},
    {SAY_TIP, "En los ejercicios grandes, descansa de 2 a 3 minutos entre series."},
    {SAY_TIP, "Duerme al menos 7 horas. El músculo se construye en la cama."},
    {SAY_TIP, "Haz una o dos series ligeras antes de la primera de verdad."},
    {SAY_TIP, "Si algo te duele de verdad, para. Terco sí, tonto no."},
    {SAY_TIP, "Primero la técnica, luego el peso. En ese orden."},
    {SAY_TIP, "Apunta la serie nada más acabarla. La memoria también se cansa."},
    {SAY_TIP, "Una repetición más que la última vez ya es progreso."},
    {SAY_TIP, "Ten el agua a mano y da un trago entre series."},
    {SAY_TIP, "Reparte la proteína entre las comidas del día."},
    {SAY_TIP, "No aguantes la respiración: suelta el aire al hacer la fuerza."},
    {SAY_TIP, "¿Mal día? Haz menos, pero ven."},
    {SAY_TIP, "Pésate siempre en ayunas y mira la media de la semana, no un día."},
    {SAY_FACT, "Tienes más de 600 músculos. Hoy no los vas a entrenar todos."},
    {SAY_FACT, "El glúteo mayor es el músculo más grande del cuerpo."},
    {SAY_FACT, "El músculo más pequeño está en el oído y mide unos 6 milímetros."},
    {SAY_FACT, "Tu corazón late unas 100.000 veces al día. Sin descansos."},
    {SAY_FACT, "\"Músculo\" viene del latín y significa \"ratoncito\"."},
    {SAY_FACT, "\"Gimnasio\" viene de \"desnudo\" en griego. Aquí, con ropa."},
    {SAY_FACT, "Cuenta la leyenda que Milón de Crotona cargaba un ternero a diario."},
    {SAY_FACT, "Hubo halterofilia en los primeros Juegos modernos: Atenas, 1896."},
    {SAY_FACT, "La barra olímpica masculina pesa 20 kilos. La femenina, 15."},
    {SAY_FACT, "Los discos olímpicos grandes miden 45 centímetros."},
    {SAY_FACT, "Las agujetas no son cristales de ácido láctico. Es un mito."},
    {SAY_FACT, "Las agujetas suelen ser peores al segundo día. De nada."},
    {SAY_FACT, "Al principio ganas fuerza sobre todo porque tus nervios aprenden."},
    {SAY_FACT, "Naim Süleymanoglu levantó 190 kilos pesando 60. En 1988."},
    {SAY_FACT, "Las pesas rusas nacieron en Rusia para pesar cosechas."},
    {SAY_FACT, "El tríceps tiene tres cabezas. El bíceps, dos. Echa cuentas."},
    {SAY_FACT, "El trofeo de Mr. Olympia es Eugen Sandow, un forzudo del siglo XIX."},
    {SAY_FACT, "Unas tres cuartas partes del músculo son agua."},
    {SAY_QUOTE, "Yo no me río. Tú tampoco."},
    {SAY_QUOTE, "¿Eso era una serie o un saludo?"},
    {SAY_QUOTE, "Las pesas no se levantan solas. Lo he comprobado."},
    {SAY_QUOTE, "El hierro no pregunta qué tal el día."},
    {SAY_QUOTE, "Se empieza con ganas. Se sigue por costumbre."},
    {SAY_QUOTE, "El día de pierna también existe. Te estoy mirando."},
    {SAY_QUOTE, "Recoge los discos. No eres un tornado."},
    {SAY_QUOTE, "Esta perilla no se hizo en un día. Tus brazos, tampoco."},
    {SAY_QUOTE, "Una vez sonreí. Fue un récord de sentadilla."},
    {SAY_QUOTE, "La toalla no es un adorno."},
    {SAY_QUOTE, "Menos espejo y más barra."},
    {SAY_QUOTE, "¿Descansando? Bien. ¿Aún descansando? Mal."},
    // 0.8. Detras, la fuente de cada una.
    {SAY_FACT, "Reír de 10 a 15 minutos gasta de 10 a 40 calorías. Aun así, yo no me río."}, // https://news.vumc.org/reporter-archive/no-joke-study-finds-laughing-can-burn-calories/
    {SAY_FACT, "En la Grecia antigua se vendía el sudor de los atletas. Tú usa la toalla."}, // https://penelope.uchicago.edu/Thayer/E/Roman/Texts/secondary/SMIGRA*/Aliptae.html
    {SAY_FACT, "El autor de Sherlock Holmes fue juez de culturismo en 1901. Elemental."}, // https://www.guinnessworldrecords.com/world-records/764545-first-bodybuilding-contest
    {SAY_FACT, "En la maratón olímpica de 1904, uno hizo un tramo en coche. No es cardio."}, // https://www.smithsonianmag.com/history/how-the-1904-marathon-became-one-of-the-weirdest-olympic-events-of-all-time-14910747/
    {SAY_FACT, "Una piedra griega de 143 kilos lleva grabado quién la levantó. Postureo antiguo."}, // https://en.wikipedia.org/wiki/Bybon
    {SAY_FACT, "En 2024, una abuela aguantó una plancha 4 horas y media. Tú tiemblas a los 40 s."}, // https://www.guinnessworldrecords.com/world-records/longest-time-in-an-abdominal-plank-position-female
    {SAY_FACT, "Imaginar que entrenaban un dedo lo hizo un 35 % más fuerte. Tú, además, ven."}, // https://sciencenews.org/article/thinking-way-stronger-muscles
    {SAY_FACT, "El flamenco descansa a una pata casi sin usar músculo. No le copies en pierna."}, // https://pmc.ncbi.nlm.nih.gov/articles/PMC5454233
    {SAY_FACT, "Del huevo crudo aprovechas la mitad de la proteína. Rocky, haz una tortilla."}, // https://pmc.ncbi.nlm.nih.gov/articles/PMC9644172/
    {SAY_FACT, "Los gladiadores se recuperaban bebiendo ceniza. Tu batido no está tan malo."}, // https://www.meduniwien.ac.at/web/en/about-us/news/detailsite/anthropology-unlocks-clues-about-roman-gladiators-eating-habits/
    {SAY_FACT, "Oscar Swahn ganó una plata olímpica con 72 años. ¿Qué decías que te dolía?"}, // https://olympics.com/en/news/antwerp-1920-tug-of-war-and-a-72-year-old-medallist
    {SAY_FACT, "Los astronautas entrenan dos horas al día. Y eso que allí nada pesa."}, // https://www.nasa.gov/missions/station/iss-research/astronaut-exercise
    {SAY_FACT, "La piel de gallina la hacen músculos diminutos. No se marcan. Lo he probado."}, // https://www.health.harvard.edu/blog/wondering-about-goosebumps-of-course-you-are-2020080320688
    {SAY_FACT, "Dicen que Milón paseó una vaca a cuestas y luego se la comió. Fase de volumen."}, // https://en.wikipedia.org/wiki/Milo_of_Croton
    {SAY_FACT, "Joseph Pilates contó que se inspiró en los gatos. Ellos no fueron a clase."}, // https://www.popsci.com/health/how-pilates-started/
    {SAY_FACT, "Jim Arrington compitió en culturismo con 90 años. Aún llegas a tiempo."}, // https://guinnessworldrecords.com/world-records/oldest-bodybuilder-male
    {SAY_FACT, "Un gorila macho come unos 20 kilos al día. Tu táper se queda corto."}, // https://nationalzoo.si.edu/animals/western-lowland-gorilla
    {SAY_FACT, "La primera 3DS pesa 235 gramos. No la apuntes como mancuerna."}, // https://www.nintendo.com/eu/media/downloads/systems_7/nintendo_3ds_24/3DS_Family_PDF_table_esES.pdf
    {SAY_FACT, "En una hora leyendo, tus ojos hacen casi 10.000 movimientos. Series largas."}, // https://www.loc.gov/everyday-mysteries/biology-and-human-anatomy/item/what-is-the-strongest-muscle-in-the-human-body/
    {SAY_FACT, "El koala duerme de 18 a 22 horas al día. Récords en banca: ninguno."}, // https://www.nationalgeographic.com/animals/mammals/k/koala/
    {SAY_FACT, "Thomas Blackthorne levantó 13 kilos con la lengua. Y tú, quejándote."}, // https://www.guinnessworldrecords.com/news/2026/4/what-is-the-strongest-part-of-the-human-body-these-records-might-surprise-you
    {SAY_FACT, "Hubo natación sincronizada individual en los Juegos. Nadie iba a destiempo."}, // https://www.mentalfloss.com/sports/olympics/when-solo-synchronized-swimming-was-olympic-sport
    {SAY_FACT, "En 1518, cientos de personas bailaron sin parar en Estrasburgo. Eso es cardio."}, // https://publicdomainreview.org/essay/the-dancing-plague-of-1518/
    {SAY_FACT, "El perezoso va al baño una vez por semana. Que no sea tu plan de entreno."}, // https://slothconservation.org/10-incredible-facts-about-the-sloth/
    {SAY_FACT, "Charles Osborne tuvo hipo 68 años. Empezó al ir a pesar un cerdo."}, // https://guinnessworldrecords.com/world-records/67619-longest-attack-of-hiccups
    {SAY_FACT, "Iñaki Perurena levantó una piedra de 322 kilos. También es poeta."}, // https://en.wikipedia.org/wiki/I%C3%B1aki_Perurena
    {SAY_FACT, "En Cieza hay un concurso de lanzar huesos de oliva. En 2016 ganó uno con 25 m."}, // https://www.ultimahora.es/noticias/sociedad/2016/08/26/216818/guardia-civil-record-lanzamiento-hueso-oliva.html
    {SAY_FACT, "En 2023, Delaney Irving ganó una carrera tras un queso. Llegó inconsciente."}, // https://www.npr.org/2023/05/30/1178773467/contestant-in-cheese-rolling-is-knocked-unconscious-but-comes-out-on-top
    {SAY_FACT, "El cuello de una hormiga aguanta miles de veces su peso. El tuyo, no. Cuídalo."}, // https://news.osu.edu/with-their-amazing-necks-ants-dont-need-high-hopes-to-do-heavy-lifting/
    {SAY_FACT, "En 2012, la tabla de Wii Fit entró en el Guinness: la báscula más vendida."}, // https://www.nintendo.com/en-gb/News/2012/It-s-official-Nintendo-s-Wii-Balance-Board-is-a-record-breaker--253133.html
    {SAY_FACT, "En un estudio, crear un hábito llevó 66 días de media. Ve contando."}, // https://www.ucl.ac.uk/news/2009/aug/how-long-does-it-take-form-habit
    {SAY_FACT, "La fuerza también es para los huesos: al cargarlos, se hacen más fuertes."}, // https://www.niams.nih.gov/health-topics/exercise-your-bone-health
    {SAY_FACT, "A una de cada diez personas, o más, le falta un músculo del antebrazo."}, // https://en.wikipedia.org/wiki/Palmaris_longus_muscle
    {SAY_FACT, "En los Juegos de 1896 se levantaba también a una mano. Ganó uno con 71 kilos."}, // https://en.wikipedia.org/wiki/Launceston_Elliot
    {SAY_TIP, "Puedes ganar músculo con mucho o poco peso, si acabas cerca del fallo."}, // https://pmc.ncbi.nlm.nih.gov/articles/PMC7927075/
    {SAY_TIP, "¿Semana liada? Un día, con una serie pesada por ejercicio, mantiene lo ganado."}, // https://pubmed.ncbi.nlm.nih.gov/33629972
    {SAY_TIP, "Apuntar lo que haces ayuda a cumplirlo. Lo dicen 138 estudios. Y yo."}, // https://www.apa.org/news/press/releases/2015/10/progress-goals
    {SAY_TIP, "Pon los cierres de la barra. Los discos también se escapan."},
    {SAY_TIP, "Ajusta el banco antes de cargar. Después da pereza y se nota."},
    {SAY_TIP, "Sube el peso poco a poco. El salto pequeño también suma."},
    {SAY_TIP, "Si vas al límite en banca, pide ayuda. Aplastarse no puntúa."},
    {SAY_TIP, "Seca el banco al acabar. Tu silueta no es un recuerdo."},
    {SAY_TIP, "Agarra firme antes de empezar. A mitad de serie ya es tarde."},
    {SAY_QUOTE, "He visto palomas con mejor postura."},
    {SAY_QUOTE, "Tu sofá me ha escrito. Dice que hoy no vuelvas pronto."},
    {SAY_QUOTE, "No es sudor. Son tus excusas saliendo."},
    {SAY_QUOTE, "Yo no duermo. Hago series de cama."},
    {SAY_QUOTE, "¿Mañana? Mañana es un ejercicio que no conozco."},
    {SAY_QUOTE, "Desayuno tornillos. Con leche, que tampoco soy un salvaje."},
    {SAY_QUOTE, "Mi primera palabra fue \"otra\"."},
    {SAY_QUOTE, "Me caí una vez. El suelo pidió perdón."},
    {SAY_QUOTE, "Esa cara guárdala para la última serie."},
    {SAY_QUOTE, "El ascensor está para bajar las pesas. Tú, por la escalera."},
    {SAY_QUOTE, "Has abierto la app. El dedo ya ha calentado."},
    {SAY_QUOTE, "Yo también tuve pelo. Me quitaba velocidad."},
    {SAY_QUOTE, "Tengo un bíceps más grande que otro. No se hablan."},
    {SAY_QUOTE, "No grito. Es que mi voz también entrena."},
    {SAY_QUOTE, "He contado tus excusas. Doce. Haz las mismas repeticiones."},
    {SAY_QUOTE, "Mi café va solo. Al gimnasio también."},
    {SAY_QUOTE, "No tengo cuello. Lo cambié por trapecio."},
    {SAY_QUOTE, "Mi signo del zodiaco es el peso muerto."},
    {SAY_QUOTE, "El lunes me tiene miedo a mí."},
    {SAY_QUOTE, "Fui a yoga una vez. La esterilla se rindió."},
    {SAY_QUOTE, "Vivo en una consola de bolsillo. No me hables de falta de espacio."},
    {SAY_QUOTE, "Llevo un rato aquí de pie. A eso lo llamo isométrico."},
    {SAY_QUOTE, "Mi psicólogo es una barra. Escucha y pesa."},
    {SAY_QUOTE, "Si buscas la motivación, mira debajo del banco. Barre, de paso."},
    {SAY_QUOTE, "Los gemelos no crecen por pena. Ya lo intenté."},
    {SAY_QUOTE, "Me pidieron un abrazo. Hice remo con esa persona."},
    {SAY_QUOTE, "Tu camiseta de entrenar pide la jubilación. Y una lavadora."},
    {SAY_QUOTE, "Mi plato favorito es el de 20."},
    {SAY_QUOTE, "Los calcetines, a juego o no. Las series, completas."},
    {SAY_QUOTE, "No soy calvo. Soy aerodinámico."},
    {SAY_QUOTE, "A mi perro lo paseo en zancadas. Está harto."},
    {SAY_QUOTE, "Yo no tengo días malos. Tengo días de pierna."},
    {SAY_QUOTE, "Cerrar la tapa no cuenta como cierre de espalda."},
    {SAY_QUOTE, "El botón Y me hace hablar. El botón de callarme no existe."},
    {SAY_QUOTE, "De pequeño pedí a los Reyes una polea. Trajeron carbón. Lo levanté."},
    {SAY_QUOTE, "Prometiste empezar el lunes. No dijiste cuál. Te he pillado."},
};
