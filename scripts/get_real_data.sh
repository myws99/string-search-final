#!/bin/bash
# 실제 데이터 다운로드 (인터넷 필요). 실패해도 나머지 실험은 그대로 돈다.
#   data/english.txt : Project Gutenberg 공개 도서 6권 (저작권 만료)
#   data/dna.txt     : NCBI 대장균 K-12 MG1655 유전체 NC_000913.3 (A, C, G, T만)
set -u
mkdir -p data
cd data

if [ ! -s english.txt ]; then
  echo "영어 원문 다운로드..."
  # 1342 Pride and Prejudice, 2701 Moby Dick, 98 A Tale of Two Cities,
  # 1661 Sherlock Holmes, 84 Frankenstein, 2600 War and Peace
  for id in 1342 2701 98 1661 84 2600; do
    curl -sfL "https://www.gutenberg.org/cache/epub/$id/pg$id.txt" >> english.txt \
      || echo "  $id 실패"
  done
fi

if [ ! -s dna.txt ]; then
  echo "DNA 서열 다운로드..."
  curl -sfL "https://eutils.ncbi.nlm.nih.gov/entrez/eutils/efetch.fcgi?db=nuccore&id=NC_000913.3&rettype=fasta&retmode=text" \
    | grep -v '>' | tr -d '\n\r' > dna.txt || echo "  DNA 실패"
fi

# 다운로드에 실패해 빈 파일이 남았다면 지운다 (실제 데이터 실험만 건너뛰게 됨)
for f in english.txt dna.txt; do
  [ -s "$f" ] || rm -f "$f"
done
ls -l english.txt dna.txt 2>/dev/null || echo "실제 데이터 없음 → 해당 실험은 건너뜁니다"
