#include <erpl_adt/adt/abapgit.hpp>
#include "adt_utils.hpp"
#include "atom_parser.hpp"
#include "protocol_kernel.hpp"

#include <tinyxml2.h>

#include <string>

namespace erpl_adt {

namespace {

const char* kReposPath = "/sap/bc/adt/abapgit/repos";
const char* kCloneContentType = "application/vnd.sap.adt.abapgit.repositories.v1+xml";

std::string RepoPath(const RepoKey& key) {
    return std::string(kReposPath) + "/" + key.Value();
}

std::string PullPath(const RepoKey& key) {
    return RepoPath(key) + "/pull";
}

// The cloned repository: from the answer if it lists it, otherwise from a
// fresh list (abapGit's ADT_Backend answers a clone with the list of objects).
// Never a repository with another URL.
Result<RepoInfo, Error> FindClonedRepo(IAdtSession& session, const IXmlCodec& codec,
                                       const RepoUrl& url, const std::string& answer) {
    auto listed = codec.ParseRepoListResponse(answer);
    if (listed.IsOk()) {
        for (const auto& repo : listed.Value()) {
            if (repo.url == url.Value()) {
                return Result<RepoInfo, Error>::Ok(repo);
            }
        }
    }
    auto found = FindRepo(session, codec, url);
    if (found.IsErr()) {
        return Result<RepoInfo, Error>::Err(std::move(found).Error());
    }
    if (!found.Value().has_value()) {
        return Result<RepoInfo, Error>::Err(Error{
            "CloneRepo", kReposPath, std::nullopt,
            "SAP accepted the clone, but the repository list does not contain " + url.Value(),
            std::nullopt, ErrorCategory::CloneError});
    }
    return Result<RepoInfo, Error>::Ok(*std::move(found).Value());
}

// The format of a synchronous pull answer is not known. A body that is no XML,
// or an HTML page, cannot be one.
bool CannotBePullAnswer(const std::string& body) {
    if (body.find_first_not_of(" \t\r\n") == std::string::npos) return false;
    tinyxml2::XMLDocument doc;
    return doc.Parse(body.data(), body.size()) != tinyxml2::XML_SUCCESS || !doc.RootElement() ||
           adt_utils::IEquals(std::string(atom_parser::LocalName(doc.RootElement()->Name())),
                              "html");
}

} // namespace

Result<std::vector<RepoInfo>, Error> ListRepos(
    IAdtSession& session,
    const IXmlCodec& codec) {

    auto response = session.Get(kReposPath);
    if (response.IsErr()) {
        return Result<std::vector<RepoInfo>, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200) {
        return Result<std::vector<RepoInfo>, Error>::Err(
            Error::FromHttpStatus("ListRepos", kReposPath, http.status_code, http.body));
    }

    return codec.ParseRepoListResponse(http.body);
}

Result<std::optional<RepoInfo>, Error> FindRepo(
    IAdtSession& session,
    const IXmlCodec& codec,
    const RepoUrl& repo_url) {

    auto repos = ListRepos(session, codec);
    if (repos.IsErr()) {
        return Result<std::optional<RepoInfo>, Error>::Err(std::move(repos).Error());
    }

    for (const auto& repo : repos.Value()) {
        if (repo.url == repo_url.Value()) {
            return Result<std::optional<RepoInfo>, Error>::Ok(repo);
        }
    }

    return Result<std::optional<RepoInfo>, Error>::Ok(std::nullopt);
}

Result<RepoInfo, Error> CloneRepo(
    IAdtSession& session,
    const IXmlCodec& codec,
    const RepoUrl& url,
    const BranchRef& branch,
    const PackageName& package,
    std::chrono::seconds timeout) {

    auto csrf = session.FetchCsrfToken();
    if (csrf.IsErr()) {
        return Result<RepoInfo, Error>::Err(std::move(csrf).Error());
    }

    auto xml = codec.BuildRepoCloneXml(url, branch, package);
    if (xml.IsErr()) {
        return Result<RepoInfo, Error>::Err(std::move(xml).Error());
    }

    HttpHeaders headers = {{"x-csrf-token", csrf.Value()}};
    auto response = session.Post(kReposPath, xml.Value(), kCloneContentType, headers);
    if (response.IsErr()) {
        return Result<RepoInfo, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();

    // Async: 202 with Location header — poll until complete.
    if (http.status_code == 202) {
        auto poll = protocol_kernel::PollAcceptedOperation(
            session,
            http,
            timeout,
            protocol_kernel::AsyncContract{
                "CloneRepo",
                kReposPath,
                "async clone operation failed",
                "async clone operation did not complete within timeout",
                ErrorCategory::CloneError});
        if (poll.IsErr()) {
            return Result<RepoInfo, Error>::Err(std::move(poll).Error());
        }

        return FindClonedRepo(session, codec, url, poll.Value().body);
    }

    // Synchronous: 200/201 with repo info in body.
    if (http.status_code == 200 || http.status_code == 201) {
        return FindClonedRepo(session, codec, url, http.body);
    }

    return Result<RepoInfo, Error>::Err(
        Error::FromHttpStatus("CloneRepo", kReposPath, http.status_code, http.body));
}

Result<PollResult, Error> PullRepo(
    IAdtSession& session,
    const IXmlCodec& /*codec*/,
    const RepoKey& repo_key,
    std::chrono::seconds timeout) {

    auto csrf = session.FetchCsrfToken();
    if (csrf.IsErr()) {
        return Result<PollResult, Error>::Err(std::move(csrf).Error());
    }

    auto path = PullPath(repo_key);
    HttpHeaders headers = {{"x-csrf-token", csrf.Value()}};
    auto response = session.Post(path, "", "application/xml", headers);
    if (response.IsErr()) {
        return Result<PollResult, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();

    // Pull is always async: 202 + Location.
    if (http.status_code == 202) {
        auto poll = protocol_kernel::PollAcceptedOperation(
            session,
            http,
            timeout,
            protocol_kernel::AsyncContract{
                "PullRepo",
                path,
                "async pull operation failed",
                "async pull operation did not complete within timeout",
                ErrorCategory::PullError});
        if (poll.IsErr()) {
            return Result<PollResult, Error>::Err(std::move(poll).Error());
        }
        return Result<PollResult, Error>::Ok(poll.Value());
    }

    // Synchronous success (e.g. no changes needed).
    if (http.status_code == 200) {
        if (CannotBePullAnswer(http.body)) {
            return Result<PollResult, Error>::Err(Error{
                "PullRepo", path, http.status_code,
                "The answer to the pull is no abapGit answer; it is unknown whether anything "
                "was pulled",
                std::nullopt, ErrorCategory::PullError});
        }
        return Result<PollResult, Error>::Ok(
            PollResult{PollStatus::Completed, http.body, std::chrono::milliseconds{0}});
    }

    return Result<PollResult, Error>::Err(
        Error::FromHttpStatus("PullRepo", path, http.status_code, http.body));
}

Result<void, Error> UnlinkRepo(
    IAdtSession& session,
    const RepoKey& repo_key) {

    auto csrf = session.FetchCsrfToken();
    if (csrf.IsErr()) {
        return Result<void, Error>::Err(std::move(csrf).Error());
    }

    auto path = RepoPath(repo_key);
    HttpHeaders headers = {{"x-csrf-token", csrf.Value()}};
    auto response = session.Delete(path, headers);
    if (response.IsErr()) {
        return Result<void, Error>::Err(std::move(response).Error());
    }

    const auto& http = response.Value();
    if (http.status_code != 200 && http.status_code != 204) {
        return Result<void, Error>::Err(
            Error::FromHttpStatus("UnlinkRepo", path, http.status_code, http.body));
    }

    return Result<void, Error>::Ok();
}

} // namespace erpl_adt
