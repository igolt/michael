# Michael JSON

Uma biblioteca de JSON em C.

## TODO
- [x] Arrumar formatação do código
- [x] Refactor
    - [x] Mover macros de dentro da função `get_token` para fora;
    - [x] Mover `json_dump` da main para o módulo da biblioteca;
    - [x] `get_token` -> `next_token`
    - [x] `MICHAEL_JSON_COMMON_TYPES` -> `MICHAEL_JSON_COMMON_FIELDS`
    - [x] Adiciona `SINGLE_CHAR_TOK_CASE`
    - [x] Adiciona `STATE_SEQ_FIRST_CHAR_CASE`
- [ ] Testes unitários
- [ ] Bug na alocação de um objeto
- [ ] Bug com objetos com mais de uma chave igual
- [ ] Implementar suporte para int/doubles
- [ ] Corrigir memory leaks
- [ ] Melhor tratamento de erros (só um pouco melhor)
