#pragma once

namespace Settings {
namespace Builder {
class SectionBuilder;
} // namespace Builder

namespace EntinyPages {

void BuildChats(Builder::SectionBuilder &builder);
void BuildRegex(Builder::SectionBuilder &builder);
void BuildDialogs(Builder::SectionBuilder &builder);
void BuildHome(Builder::SectionBuilder &builder);
void BuildProfile(Builder::SectionBuilder &builder);
void BuildMedia(Builder::SectionBuilder &builder);
void BuildPrivacy(Builder::SectionBuilder &builder);
void BuildAntiDeletion(Builder::SectionBuilder &builder);
void BuildNetwork(Builder::SectionBuilder &builder);
void BuildProxy(Builder::SectionBuilder &builder);
void BuildAi(Builder::SectionBuilder &builder);
void BuildTranslator(Builder::SectionBuilder &builder);
void BuildAppearance(Builder::SectionBuilder &builder);
void BuildSystem(Builder::SectionBuilder &builder);

} // namespace EntinyPages
} // namespace Settings
