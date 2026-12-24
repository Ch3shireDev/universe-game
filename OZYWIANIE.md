# Jak ożywić świat bez armii grafików

Sztuczki z gier z otwartym światem i to, co z nich zrobiliśmy wzorem zamiast ręcznie.

| Sztuczka | Skąd | U nas |
|---|---|---|
| Dźwięk w trzech warstwach: tło, grupy, pojedyncze źródła; tło zmienia się z wysokością i parkiem, a tłum ma osobne brzmienie małej i dużej grupy | [Prototype, Nowy Jork](https://gamedeveloper.com/audio/dynamic-game-audio-ambience-bringing-i-prototype-i-s-new-york-city-to-life) | `Sound::around`: nagrania ulicy i placu, głośność z liczby ludzi, do tego 4 najbliższe auta. Małej i dużej grupy jeszcze nie rozróżniamy |
| Ptak odzywa się rzadko i każdy gatunek w swoim rytmie | [Yonder](https://www.gamedeveloper.com/audio/yonder-the-cloud-catcher-chronicles-an-episodic-audio-journal-episode-two-40-species-of-noise) | nagranie ptaków w mieście, w nocy świerszcze |
| Roślinność sadzona na karcie z map gęstości, osobno drzewa, krzewy i runo | [Horizon Zero Dawn, GDC 2017](https://www.guerrilla-games.com/read/gpu-based-procedural-placement-in-horizon-zero-dawn) | `trees.comp`, `verge.comp` (paprocie, jagodziny), `scatter` w `houses.comp` (kłody, pniaki, głazy, gałęzie) |
| Tysiące ludzi, z których tylko niewielu ma pełną sztuczną inteligencję | [Assassin's Creed Unity, GDC 2015](https://www.gdcvault.com/play/1022141/Massive-Crowd-on-Assassin-s) | przechodnie i auta istnieją tylko wokół gracza (`Crowd::wander`, `Traffic`), pojawiają się poza kadrem |
| Miasto z reguł, które można poprawiać i puszczać od nowa | [Spider-Man, GDC 2019](https://gdcvault.com/play/1025765) | okna, szyldy, balkony, śmieci i krzywizny wynikają z numeru budynku i miejsca |

Z wykładów o Unity i Spider-Manie znamy tylko streszczenia: same nagrania są za logowaniem.

## Czego jeszcze brakuje
- Skrzyżowania: auta zwalniają przed sobą, ale nie czekają na światłach.
- Ptaki w locie, psy, rowerzyści, tramwaje, otwierające się drzwi.
- W wymyślonych miastach nie ma ruchu ani ludzi, są tylko zaparkowane auta i śmieci.
- Ulice wymyślonych przedmieść to nadal równa kratka.
