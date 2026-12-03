# PeeledOS

PeeledOS v7은 Anbernic **RG DS Plus**용 커스텀 펌웨어입니다. BananaOS 0.5.3.6을 기반으로 한국어 메뉴와 PeeledOS 애니메이션을 넣었습니다.

PeeledOS v7 is a custom firmware for the Anbernic RG DS Plus, based on BananaOS 0.5.3.6.

## v7 변경 사항

- 부팅, 첫 실행 환영 화면, 종료에 PeeledOS 애니메이션을 적용했습니다.
- 설정에서 한국어 메뉴를 선택할 수 있습니다.
- 게임을 시작할 때 메뉴의 이미지 캐시를 비워 메모리를 반환합니다.

## 설치

빌드 버전은 `0.5.3.6-peeled.v7`입니다. 아래는 제작한 파일의 이름이며 GitHub Releases에는 아직 업로드하지 않았습니다.

| 용도 | 파일 | 설치 방법 |
| --- | --- | --- |
| 새 microSD 카드 | `PeeledOS-v7-rgds-plus.img.gz` | 이미지 쓰기 도구로 카드에 기록합니다. 대상 카드의 기존 데이터는 지워집니다. |
| 기존 RG DS Plus용 BananaOS 카드 | `banana-rgds-plus-0.5.3.6-peeled.v7.update.tar` | 압축을 풀지 않고 카드의 `banana/updates/`에 복사한 뒤 설정 → 시스템 → 업데이트에서 선택합니다. |

두 파일의 SHA-256은 빌드와 함께 제공되는 `SHA256SUMS`에서 확인할 수 있습니다.

## 검증 상태

공식 BananaOS 0.5.3.6 시스템에 새로 컴파일한 ARM64 메뉴를 넣어 v7 설치 파일을 만들었습니다. QEMU에서 한국어 로딩과 애니메이션, 캐시 해제 후 메뉴 렌더링을 확인했습니다. RG DS Plus 실기 부팅과 메모리 절감량은 아직 확인이 필요합니다.

## 소스 빌드

Linux에서 `make rgds-plus`로 Buildroot 이미지 빌드를 시작할 수 있습니다. 출력 경로는 `output/rgds-plus/images/`입니다. 메뉴 개발에는 `make ui`와 `make test`를 사용합니다. [아키텍처 문서](docs/ARCHITECTURE.md)

## 원본 프로젝트와 라이선스

PeeledOS는 JorreFog와 BananaOS 기여자들의 작업을 기반으로 합니다. 기존 안내와 기여자 목록은 원본 저장소에서 확인할 수 있습니다. [BananaLinux 원본](https://github.com/JorreFog/BananaLinux)

[MIT 라이선스](LICENSE) · [서드파티 구성 요소와 라이선스](THIRD_PARTY.md)
