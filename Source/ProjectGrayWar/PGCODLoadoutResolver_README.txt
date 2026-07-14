GrayWar COD Loadout Resolver v1c SAFE

Esse patch NAO mexe no APGCharacter, Fire(), ADS true aim, recoil, spread, dano, bots ou multiplayer.

Arquivos criados:
- PGCODLoadoutResolverLibrary.h
- PGCODLoadoutResolverLibrary.cpp

Para que serve:
- Calcular stats finais de uma arma Data Asset com attachments aplicados.
- Validar attachment por slot.
- Evitar dois attachments no mesmo slot.
- Calcular multiplicadores de perks.
- Manter a regra do GrayWar: hitscan/direct-hit e ADS true aim.

Por que fizemos isso:
- O GrayWar nao deve ter cinco armas fixas no codigo.
- O futuro e create-a-class tipo CoD antigo: armas, attachments, perks e classes configuradas por dados.

Proximo passo depois de compilar:
- Integrar esse resolver ao bridge do APGCharacter para que Primary/Secondary Data Assets usem attachments/perks sem quebrar o gunplay atual.