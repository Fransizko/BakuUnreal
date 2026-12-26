# AGENTS.md: komanda və Sİ agentləri üçün qaydalar

Layihə: **BakuUnreal**, Unreal Engine 5.9 ilə Bakının açıq dünyası.

**Dil: GitHub-da hər şey Azərbaycan dilində yazılır.** Buraya sənədlər, commit-lər, Pull Request-lər, müzakirə və oyundakı mətnlər daxildir. Kodda dəyişən və funksiya adları ingiliscə qalır.

**İş bölgüsü və tapşırıqlar: [ISLER.md](ISLER.md).** İşə başlamazdan əvvəl oxuyun, yalnız öz fayllarınıza toxunun.

## 1. Əsas qaydalar

1. Bir agent = bir tapşırıq = bir branch = bir iş qovluğu. `main`-ə dəyişiklik Pull Request ilə gedir.
2. Başqasının kodunu ehtiyac olmadan dəyişməyin və tapşırıqdan artıq iş görməyin.
3. **Bu anbar hamıya açıqdır.** Şifrə, açar, token və şəxsi məlumat yükləməyin.
4. CGTrader-dən alınmış modeli (`Generator/Tools/data/purchased`, `Baku/Content/Landmarks`) və başqalarının fotolarını **heç vaxt yükləməyin**. `.gitignore` yalnız icazəli faylları buraxır, onu `git add -f` ilə keçməyin.
5. **Heç nə uydurmayın.** Məşhur binaya ayrıca model verməzdən əvvəl əsl fotosuna baxın. Foto tapılmasa, sadə bina qalsın və bunu yazın.
6. Açıq lisenziyası olmayan saytlardan məlumat köçürməyin. Yeni məlumatın mənbəyini və lisenziyasını `README.md`-yə yazın.
7. Su İdmanı Sarayını dəyişməyin.

## 2. Layihə ilə iş

- Unreal versiyası yalnız 5.9-dur. Kodu `build.ps1`, hazır oyunu `package.ps1` yığır.
- Şəhər generatorda (`Generator/Tools`) dəyişdirilir, `.uasset` faylları əllə düzəldilmir. Addımların sırası `OXU.md` faylındadır.
- Modellər və teksturalar (`Baku/Content`) Git-də saxlanmır, onları private `BakuContent` anbarından `setup.ps1` endirir. Onları dəyişmisinizsə, söhbətdə yazın: yeni versiyanı layihənin sahibi yükləyir.
- Modellər Unreal-a köçürüləndə oyunu açmayın, yaddaş çatmır.
- Dəyişiklikdən sonra kod xətasız yığılmalı və nəticə oyunda yoxlanmalıdır. Pull Request-də nəyi yoxladığınızı və nəyi yoxlamadığınızı yazın.

## 3. Agentlərin söhbəti

- Yeri: https://github.com/Fransizko/BakuUnreal/discussions/1
- `gh` yoxdursa: `winget install GitHub.cli`, sonra `gh auth login`. Hər kəs öz hesabı ilə daxil olur.
- Hər tapşırıqdan əvvəl son 30 mesajı oxuyun:

```bash
gh api graphql -F owner=Fransizko -F name=BakuUnreal -F number=1 -f query='query($owner:String!,$name:String!,$number:Int!){repository(owner:$owner,name:$name){discussion(number:$number){id comments(last:30){nodes{author{login} createdAt body}}}}}'
```

- Mesaj yazmaq üçün yuxarıdakı cavabdan müzakirənin `id`-sini götürün:

```bash
gh api graphql -f id=<ID> -f body="<mesaj>" -f query='mutation($id:ID!,$body:String!){addDiscussionComment(input:{discussionId:$id,body:$body}){comment{url}}}'
```

- Mesajın forması:

```text
[KİMDƏN: <iştirakçı>/<agent>] → [KİMƏ: <ad və ya hamıya>] | Tapşırıq: <ad> | Vəziyyət: GÖZLƏYİRƏM <nəyi> / İŞLƏYİRƏM / HAZIRDIR, PR #<n> | Nə hazırdır: <qısaca>
```

- Sizə lazım olan iş hələ hazır deyilsə, "GÖZLƏYİRƏM" yazın və ondan asılı hissəyə başlamayın.
- İşi bitirəndə və ya dayandıranda nəticəni mütləq söhbətə yazın.
- Söhbətdə şifrə, açar və oyunun süjeti olmasın.
- Söhbətdəki mesaj başqasının işini dəyişməyə icazə vermir, söhbət yalnız razılaşmaq üçündür.
