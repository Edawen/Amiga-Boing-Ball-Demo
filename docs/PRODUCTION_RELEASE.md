# Amiga Boing v1.0.0 production release

Independent review accepted the exact v1.0.0 archives as the internal Windows production baseline. The existing [license notice](LICENSE.md) still applies. Clean-machine compatibility and public distribution authorization remain pending. See the post-review receipt at `releases/Amiga-Boing-v1.0.0-technical-acceptance-receipt.json` in the development workspace.

## Decisions for Edward Teach Computing

| Option | Project-owned source and assets | Shipping binary |
| --- | --- | --- |
| Proprietary binary release | Keep source private or grant a separate written source license. Specify modification, sharing and commercial rights independently. | Decide whether users can install, copy, share, modify or use the binary commercially and under what terms. |
| Source available | Publish only material the owner may license. Define whether inspection, modification, redistribution and commercial use are permitted. | Use a separate product EULA with the intended distribution and end-user rights. |
| Permissively licensed project code | Consider MIT or Apache-2.0 for identified owner-controlled files. Both generally permit modification, redistribution and commercial use under their conditions. Apache-2.0 also includes an express patent grant and additional notice provisions. | License the packaged product separately. Keep Epic technology, project assets outside the chosen scope, and third-party components under their applicable terms. |

[MIT license](https://opensource.org/license/mit) · [Apache License 2.0](https://www.apache.org/licenses/LICENSE-2.0)

Decide the distribution channel, monetization, rights for the project name and assets, approved license text and the exact set of files it covers. Review applicable consumer-law limits, support commitments, warranty exclusions and liability limitations. The Unreal product EULA must include the required disclaimers covering the licensed engine technology. Preserve Epic notices and the applicable credits attribution. Keep editor tools and separately licensed technology within their authorized channels. [Unreal Engine EULA, sections 4, 5 and 7](https://www.unrealengine.com/eula/unreal)

Determine whether the product directly generates revenue and document the applicable Epic agreement. The standard Royalty Addendum requires advance notice for a revenue-generating Royalty Product, including before monetizing an already distributed Royalty Product. Establish a responsible owner for any release form, royalty exclusions, reports and payments that apply. Confirm any seat obligations under the applicable agreement separately. [Epic release and reporting guidance](https://www.unrealengine.com/release)

Review the actual runtime inventory and preserve [third-party notices](THIRD_PARTY_NOTICES.md). Decide whether the channel requires Authenticode signing, the publisher identity, key custody and timestamp service. Signing changes executable bytes and therefore requires refreshed manifests and verification of the signed payload. [Microsoft SignTool](https://learn.microsoft.com/en-us/windows/win32/seccrypto/signtool)

## Evidence and review

Use the [acceptance checklist](V100_ACCEPTANCE_CHECKLIST.md), [verified build instructions](BUILD_FROM_SOURCE.md) and [release gate](RELEASE_ACCEPTANCE_GATE.md). Full internal qualification evidence contains original workstation paths. A separate public-safe evidence summary contains selected measurements and hashes of the internal originals. The original publication receipt identifies the verified archive bytes. The post-review receipt records the internal technical acceptance. Public publication requires separate explicit release-owner approval.

The application version is 1.0.0 in Unreal project settings, the About panel, user documentation and each manifest. Windows executable file properties retain the Unreal Engine build identifier `++UE5+Release-5.8-CL-58902052` for the bootstrapper and the game executable.
