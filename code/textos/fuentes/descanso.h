// Lo que cuenta el entrenador en el descanso entre series. Mismo formato que frases.h.
// Los consejos y los datos salen de las fuentes que lleva cada uno; las frases sueltas son nuestras.
#pragma once
#include "frases.h"
static const struct { unsigned char kind; const char *s; } REST_SAY[] = {
    // Descanso. Singer y otros, 2024 (fspor.2024.1429789). Bogdanis y otros, 1995 (PubMed 7714837). PMC9987442.
    {SAY_TIP, "Descansa más de un minuto entre series: ayuda un poco a crecer."},
    {SAY_TIP, "Para crecer, descansar más de 90 segundos no ha demostrado ser mejor."},
    {SAY_TIP, "Estirar entre series puede quitarte repeticiones. Déjalo para el final."},
    {SAY_FACT, "Minuto y medio después de un esprint tienes un 65 % de la fosfocreatina."},
    {SAY_FACT, "Tras un esprint a tope, ni 6 minutos bastan para recuperarlo todo."},
    // Esfuerzo. Robinson y otros, 2024 (eurekalert 1053119).
    {SAY_TIP, "Para crecer, acaba la serie a 5 repeticiones del fallo o menos."},
    {SAY_TIP, "Para ganar fuerza no hace falta el fallo. Deja de 3 a 5 repeticiones."},
    // Volumen. Baz-Valle y otros, 2022 (PMC8884877). Schoenfeld y otros, 2019 (PMC6303131).
    {SAY_TIP, "Si ya tienes experiencia, busca de 12 a 20 series por músculo a la semana."},
    {SAY_FACT, "Con tres sesiones de 13 minutos a la semana ya se gana fuerza."},
    // Recorrido. Schoenfeld y Grgic, 2020 (PMC6977096).
    {SAY_TIP, "En pierna, recorrido completo. Hace crecer más que quedarse a medias."},
    // Comer y dormir. PMC5867436, PMC7871530, PMC7777221, PMC7785053.
    {SAY_TIP, "Con 1,6 gramos de proteína por kilo al día vas bien. Más no suma músculo."},
    {SAY_TIP, "Si tomas creatina, con 3 a 5 gramos al día basta. La fase de carga sobra."},
    {SAY_TIP, "Un café una hora antes ayuda un poco. Por la noche, te roba el sueño."},
    {SAY_FACT, "Una noche sin dormir baja un 18 % la fabricación de músculo. A la cama."},
    // Tecnica y salud. Mayo Clinic y Harvard Health (consejos de entrenamiento de fuerza).
    {SAY_TIP, "Echa el aire al levantar. Cógelo al bajar."},
    {SAY_TIP, "No bloquees codos ni rodillas. Deja una pizca de flexión."},
    {SAY_TIP, "Deja 48 horas antes de repetir el mismo músculo."},
    {SAY_TIP, "Calienta de 5 a 10 minutos. En frío no se baten récords."},
    {SAY_TIP, "Si vienes de un catarro, espera un día o dos más. El hierro no se va."},
    // Movil y redes. Universidad de Bolonia, 2021 (cris.unibo.it 11585/945201).
    {SAY_TIP, "Media hora de redes antes de entrenar te hace rendir menos. Guarda el móvil."},
    // Salud y cuerpo. PURE, 2015 (eurekalert 491049). BMJ, 2022. OMS. PubMed 39159314. PMC6195649. Biblioteca del Congreso.
    {SAY_FACT, "La fuerza de tu mano predice la mortalidad mejor que la tensión arterial."},
    {SAY_FACT, "Hacer de 30 a 60 minutos de fuerza a la semana se asocia a vivir más."},
    {SAY_FACT, "La OMS pide ejercicios de fuerza dos días o más por semana. Vas bien."},
    {SAY_FACT, "El músculo recuerda: tras un parón guarda núcleos que ganó entrenando."},
    {SAY_FACT, "La segunda vez que haces un ejercicio deja menos agujetas que la primera."},
    {SAY_FACT, "El músculo que tira con más fuerza es el sóleo. Está en la pantorrilla."},
    {SAY_FACT, "La mandíbula aprieta con unos 90 kilos en las muelas. No la entrenes."},
    // Historia. Wikipedia (Dumbbell, Halteres). JSTOR Daily. Les Mills.
    {SAY_FACT, "En inglés, mancuerna es \"campana muda\". Viene de los campaneros."},
    {SAY_FACT, "En la antigua Grecia saltaban con pesas de 2 a 9 kilos en las manos."},
    {SAY_FACT, "La cinta de andar nació en 1818 como castigo para presos."},
    {SAY_FACT, "Un médico sueco, Gustav Zander, ya hacía máquinas de gimnasio en el XIX."},
    // Records. Guinness World Records.
    {SAY_FACT, "En 2025, Hafthor Björnsson levantó 510 kilos del suelo. De una vez."},
    {SAY_FACT, "En 2020, George Hood aguantó una plancha más de 8 horas."},
    {SAY_FACT, "En 2018, Tazio Gavioli hizo 36 dominadas seguidas con los meñiques."},
    {SAY_FACT, "En 2020, Jarrad Young hizo 2.919 flexiones en una hora."},
    // Del entrenador.
    {SAY_QUOTE, "Respira. La siguiente serie no se va a ir a ningún sitio."},
    {SAY_QUOTE, "Descansar es parte del trabajo. Quejarse, no."},
    {SAY_QUOTE, "Bebe un trago y piensa en la siguiente."},
    {SAY_QUOTE, "Si te da para cantar, ya has descansado."},
    {SAY_QUOTE, "Suelta los hombros. No son pendientes."},
    {SAY_QUOTE, "Agarrar el móvil no cuenta como ejercicio de agarre."},
    // 0.8. Detras, la fuente de cada una.
    {SAY_FACT, "Decir tacos da algo más de fuerza en las manos. Pero bajito."}, // https://www.keele.ac.uk/pressreleases/2017/new-research-finds-swearing-can-make-you-stronger.php
    {SAY_FACT, "El burpee lo inventó el señor Burpee. Su prueba tenía cuatro. Solo cuatro."}, // https://en.wikipedia.org/wiki/Burpee_(exercise)
    {SAY_FACT, "En la maratón olímpica de 1904, un corredor se echó una siesta. Tú, no."}, // https://www.smithsonianmag.com/history/how-the-1904-marathon-became-one-of-the-weirdest-olympic-events-of-all-time-14910747/
    {SAY_FACT, "Shizo Kanakuri tardó 54 años en acabar una maratón. Tú descansa menos."}, // https://www.guinnessworldrecords.com/world-records/585341-longest-time-to-complete-a-marathon
    {SAY_FACT, "En Finlandia hay un mundial de cargar esposas. Se gana su peso en cerveza."}, // https://www.euronews.com/culture/2025/07/04/everything-you-need-to-know-about-the-wife-carrying-world-championship-in-finland
    {SAY_FACT, "Hay un escarabajo que arrastra 1.141 veces su peso. Vive en el estiércol."}, // https://www.qmul.ac.uk/news/latest-news/2010/se/pulling-power-points-the-way-to-the-worlds-strongest-insect.html
    {SAY_FACT, "Tu 3DS te da una moneda cada 100 pasos. Máximo, 10 al día. Sácala a pasear."}, // https://en-americas-support.nintendo.com/app/answers/detail/a_id/230/~/how-do-i-earn-play-coins%3F
    {SAY_FACT, "El músculo de un chimpancé rinde 1,35 veces más que el tuyo. Y sin batidos."}, // https://pmc.ncbi.nlm.nih.gov/articles/PMC5514706
    {SAY_FACT, "A los gladiadores los llamaban \"comedores de cebada\". Equipo hidratos."}, // https://www.meduniwien.ac.at/web/en/about-us/news/detailsite/anthropology-unlocks-clues-about-roman-gladiators-eating-habits/
    {SAY_FACT, "Tirar de la cuerda fue deporte olímpico hasta 1920. Exijo que vuelva."}, // https://olympics.com/en/news/antwerp-1920-tug-of-war-and-a-72-year-old-medallist
    {SAY_FACT, "Con 70 años, Jack LaLanne remolcó 70 barcas a nado. Tú, la bolsa del súper."}, // https://en.wikipedia.org/wiki/Jack_LaLanne
    {SAY_FACT, "Un oso pasa 110 días en la cueva y pierde un 29 % de fuerza. Tú no eres un oso."}, // https://www.sciencedaily.com/releases/2007/04/070424121841.htm
    {SAY_FACT, "La gamba mantis pega a unos 80 km/h. Si está en tu banco, cédeselo."}, // https://www.nationalgeographic.com/science/article/the-mantis-shrimp-has-the-worlds-fastest-punch?loggedin=true
    {SAY_FACT, "La vaca Azul Belga sale musculada por una mutación. Nunca ha pagado cuota."}, // https://vgl.ucdavis.edu/test/double-muscling-belgian-blue-cattle
    {SAY_FACT, "En tenis, gruñir subió un 3,8 % la velocidad de la bola. Tú, con medida."}, // https://umimpact.umt.edu/en/publications/grunting-in-tennis-increases-ball-velocity-but-not-oxygen-cost/
    {SAY_FACT, "Edith Murway-Traina compitió levantando pesas con 98 años. Di otra excusa."}, // https://www.guinnessworldrecords.com/world-records/651822-oldest-competitive-powerlifter-female
    {SAY_FACT, "En 1891, un bebé de menos de un mes se colgó de una barra 2 minutos y medio."}, // https://pmc.ncbi.nlm.nih.gov/articles/PMC3384944
    {SAY_FACT, "Hay un mundial de pulsos con los dedos del pie. Entrena también eso."}, // https://en.wikipedia.org/wiki/Toe_wrestling
    {SAY_FACT, "La trompa del elefante tiene unos 90.000 haces de músculo. Menudo bíceps."}, // https://phys.org/news/2023-09-giants-microscopic-muscles-reveal-dexterous.html
    {SAY_FACT, "En 2025, un hombre levantó 64,4 kilos con la barba. Mi perilla toma nota."}, // https://www.guinnessworldrecords.com/world-records/heaviest-weight-lifted-by-human-beard
    {SAY_FACT, "Usain Bolt contó que comió unos 1.000 nuggets en Pekín. Tú no eres Bolt."}, // https://time.com/3912896/usain-bolt-chicken-mcnuggets-olympics
    {SAY_FACT, "Un biólogo puso gambas a correr en una cinta. Ninguna miraba el móvil."}, // https://www.snexplores.org/article/shrimp-treadmills-some-science-only-sounds-silly
    {SAY_FACT, "El sartorio, en el muslo, se llama así por los sastres. Aun así, no cose."}, // https://en.wikipedia.org/wiki/Sartorius_muscle
    {SAY_FACT, "En 2023, un marine corrió la maratón de Londres con una nevera a la espalda."}, // https://marathonhandbook.com/marathon-fridge-record/
    {SAY_FACT, "En un estudio, quien pagaba cuota mensual iba unas 4 veces al mes. Gánales."}, // https://eml.berkeley.edu/%7Eulrike/Papers/gym.pdf
    {SAY_FACT, "En 2003, Perurena levantó 100 kilos 1.700 veces. Tardó 9 horas. Tú, tres series."}, // https://en.wikipedia.org/wiki/I%C3%B1aki_Perurena
    {SAY_FACT, "Tu cerebro es un 2 % de tu peso y gasta un 20 % de la energía. Úsalo."}, // https://pmc.ncbi.nlm.nih.gov/articles/PMC124895
    {SAY_FACT, "El corazón de la ballena azul baja a 2 latidos por minuto. Eso es descansar."}, // https://news.stanford.edu/stories/2019/11/first-ever-recording-blue-whales-heart-rate
    {SAY_FACT, "\"Calistenia\" viene de \"belleza\" y \"fuerza\" en griego. Elige al menos una."}, // https://www.saturdayeveningpost.com/2020/07/in-a-word-beauty-and-strength-in-calisthenics/
    {SAY_FACT, "La fuerza aguanta unas 3 semanas sin entrenar. Después empieza a bajar."}, // https://pubmed.ncbi.nlm.nih.gov/23529287/
    {SAY_FACT, "Entrenar fuerza reduce mucho las lesiones deportivas. Estirar, casi nada."}, // https://pubmed.ncbi.nlm.nih.gov/24100287/
    {SAY_FACT, "Entrenar fuerza también ayuda al ánimo. Se vio en 33 ensayos."}, // https://pmc.ncbi.nlm.nih.gov/articles/PMC6137526
    {SAY_FACT, "El músculo con el nombre más largo está junto a la nariz. Sirve para gruñir."}, // https://en.wikipedia.org/wiki/Levator_labii_superioris_alaeque_nasi_muscle
    {SAY_FACT, "Eddie Hall levantó 500 kilos en 2016 y perdió la vista unas horas."}, // https://www.euronews.com/2018/11/09/strongman-eddie-hall-recalls-500kg-deadlift-i-woke-up-in-a-massive-pool-of-blood
    {SAY_TIP, "Si buscas fuerza máxima, usa pesos altos: de 1 a 5 repeticiones."}, // https://pmc.ncbi.nlm.nih.gov/articles/PMC7927075/
    {SAY_TIP, "Saltarte un día no rompe el hábito. Saltarte muchos, sí."}, // https://www.ucl.ac.uk/news/2009/aug/how-long-does-it-take-form-habit
    {SAY_TIP, "Repite siempre la misma técnica. Si cambia, no sabes si has mejorado."},
    {SAY_TIP, "Deja lo más difícil para el principio, cuando aún tienes fuerzas."},
    {SAY_TIP, "Si balanceas el cuerpo, baja el peso. Los columpios están en el parque."},
    {SAY_TIP, "Mira dónde pones los pies antes de levantar nada del suelo."},
    {SAY_TIP, "Deja la mochila fuera del paso. Hay gente que anda mirando al techo."},
    {SAY_TIP, "Controla el peso arriba y abajo. Si cae solo, lo entrena la gravedad."},
    {SAY_QUOTE, "Descansa. Mis cejas siguen trabajando."},
    {SAY_QUOTE, "El suelo está cómodo, ¿eh? Pues arriba."},
    {SAY_QUOTE, "Respira por la nariz. Quéjate por dentro."},
    {SAY_QUOTE, "Ese banco no es una hamaca."},
    {SAY_QUOTE, "Aprovecha y recoge esa mancuerna. Lleva ahí desde ayer."},
    {SAY_QUOTE, "Si puedes contarme tu vida, puedes hacer otra serie."},
    {SAY_QUOTE, "Tranquilidad. El peso te espera. No tiene planes."},
    {SAY_QUOTE, "Un trago de agua. Uno. No vacíes la fuente."},
    {SAY_QUOTE, "¿Tiemblan las piernas? Es que aplauden."},
    {SAY_QUOTE, "Bostezar no quema nada. Lo he medido."},
    {SAY_QUOTE, "Mirar la barra con odio no la mueve. Ayuda, pero no la mueve."},
    {SAY_QUOTE, "No estás descansando. Estás cargando el ataque especial."},
    {SAY_QUOTE, "Yo contaría ovejas, pero las uso de pesas."},
    {SAY_QUOTE, "El reloj baja. Tus hombros también deberían."},
    {SAY_QUOTE, "Seca el sudor. Pareces un helado en agosto."},
    {SAY_QUOTE, "¿Que si queda mucho? Queda lo justo para que te quejes."},
    {SAY_QUOTE, "No mires al de al lado. Él también está fingiendo."},
    {SAY_QUOTE, "Sacude los brazos. No, no vas a volar."},
    {SAY_QUOTE, "La próxima serie viene con hambre. Tú también."},
    {SAY_QUOTE, "Piensa en la serie. No en la croqueta. Bueno, en la croqueta después."},
    {SAY_QUOTE, "Si alguien pregunta cuánto te queda, dile que toda la vida."},
    {SAY_QUOTE, "Ponerse de pie ya es media sentadilla."},
};
